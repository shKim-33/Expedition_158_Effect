#include "ComputeTrailEmitter.h"

#include "ClientInstance.h"
#include "ComputeShaderCom.h"
#include "ComputeStructuredBuffer.h"
#include "EffectEmitterMath.h"
#include "EffectMaterialScalarModulationRuntime.h"
#include "EffectSeedHash.h"
#include "EffectTexturePath.h"
#include "GameInstance.h"
#include "Renderer_Define.h"
#include "Texture.h"
#include "UIPreviewManager.h"

namespace
{
bool Is_ChangeWeaponPreviewActive()
{
    const Shared<UIPreviewManager> previewManager = CLIENT ? CLIENT->Get_PreviewManager() : nullptr;
    return previewManager != nullptr &&
        previewManager->Is_Active() &&
        previewManager->Get_ActivePanel() == PreviewShotPanel::ChangeWeapon;
}

EffectTrailSample Catmull_RomTrailSample(
    const EffectTrailSample& p0,
    const EffectTrailSample& p1,
    const EffectTrailSample& p2,
    const EffectTrailSample& p3,
    const float ratio)
{
    EffectTrailSample result{};
    result.baseWorldPosition = EmitterMath::Catmull_Rom(
        p0.baseWorldPosition,
        p1.baseWorldPosition,
        p2.baseWorldPosition,
        p3.baseWorldPosition,
        ratio
    );
    result.tipWorldPosition = EmitterMath::Catmull_Rom(
        p0.tipWorldPosition,
        p1.tipWorldPosition,
        p2.tipWorldPosition,
        p3.tipWorldPosition,
        ratio
    );

    return result;
}

EffectTrailSample Lerp_TrailSample(const EffectTrailSample& from, const EffectTrailSample& to, const float ratio)
{
    const float clampedRatio = clamp(ratio, 0.f, 1.f);

    EffectTrailSample result{};
    result.baseWorldPosition = Vec3::Lerp(from.baseWorldPosition, to.baseWorldPosition, clampedRatio);
    result.tipWorldPosition = Vec3::Lerp(from.tipWorldPosition, to.tipWorldPosition, clampedRatio);
    return result;
}

Vec3 Compute_TrailCenter(const EffectTrailSample& sample)
{
    return (sample.baseWorldPosition + sample.tipWorldPosition) * 0.5f;
}

float Compute_TrailCenterDistance(const EffectTrailSample& from, const EffectTrailSample& to)
{
    return (Compute_TrailCenter(to) - Compute_TrailCenter(from)).Length();
}

float Compute_TrailMotionDistance(const EffectTrailSample& from, const EffectTrailSample& to)
{
    // 회전 중 center 이동이 상쇄되어도 sample 생성을 유지하도록 base, tip, center 중 최대 이동량을 사용한다.
    const float baseDistance = (to.baseWorldPosition - from.baseWorldPosition).Length();
    const float tipDistance = (to.tipWorldPosition - from.tipWorldPosition).Length();
    const float centerDistance = Compute_TrailCenterDistance(from, to);
    return max(centerDistance, max(baseDistance, tipDistance));
}
}

IMPLEMENT_REFLECTION(ComputeTrailEmitter)
{
    auto& info = GetStaticReflectionInfo();
    info.properties.clear();
    info.displayName = "ComputeTrailEmitter";
    info.category = "Effect";

    return true;
}

ComputeTrailEmitter::ComputeTrailEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context)
    : EffectEmitter{ device, context }
{
}

ComputeTrailEmitter::ComputeTrailEmitter(const ComputeTrailEmitter& prototype)
    : EffectEmitter{ prototype }
{
}

ComputeTrailEmitter::~ComputeTrailEmitter()
{
    Free();
}

HRESULT ComputeTrailEmitter::Initialize_Prototype()
{
    return S_OK;
}

HRESULT ComputeTrailEmitter::Initialize(void* arg)
{
    if (nullptr != arg)
        _desc = *static_cast<ComputeTrailEmitterDesc*>(arg);

    _desc.historyCount = max(2u, _desc.historyCount);
    _desc.segmentLifetime = max(1e-3f, _desc.segmentLifetime);
    _desc.width = max(1e-3f, _desc.width);
    _desc.sampleSpacing = max(1e-3f, _desc.sampleSpacing);
    _desc.curveSubdivision = min(_desc.curveSubdivision, kMaxCurveSubdivision);
    _desc.sideFade = clamp(_desc.sideFade, 1e-3f, 0.49f);
    _desc.maxTrailLength = max(0.f, _desc.maxTrailLength);
    _desc.tailFadeLength = max(0.f, _desc.tailFadeLength);
    _desc.spawnPerUnit.spawnPerUnit = max(0.f, _desc.spawnPerUnit.spawnPerUnit);
    _desc.spawnPerUnit.unitScalar = max(1e-4f, _desc.spawnPerUnit.unitScalar);
    _desc.spawnPerUnit.movementTolerance = max(0.f, _desc.spawnPerUnit.movementTolerance);
    _desc.spawnPerUnit.maxFrameDistance = max(0.f, _desc.spawnPerUnit.maxFrameDistance);

    CHECK_FAILED(__super::Initialize(&_desc), E_FAIL);
    Resample_SegmentLifetime();
    CHECK_FAILED(Ready_Components(), E_FAIL);

    return S_OK;
}

void ComputeTrailEmitter::Update(float timeDelta)
{
    Sync_FromEffectOwner();
    _materialElapsedTime += max(0.f, timeDelta);
    Update_History(timeDelta);
    CHECK_FAILED_THROTTLED(Dispatch_Compute(), 60);
}

void ComputeTrailEmitter::Late_Update(float)
{
    if (_drawSegmentCount > 0 && Is_Visible())
        GAME->Add_RenderGroup(Resolve_RenderGroup(), GetSharedPtr<GameObject>());
}

HRESULT ComputeTrailEmitter::Render()
{
    CHECK_FAILED_THROTTLED(Bind_ShaderResources(), 60, E_FAIL);

    CHECK_FAILED_THROTTLED(_shader->Begin(Resolve_ShaderPassIndex()), 60, E_FAIL);

    const bool writeChangeWeaponPreviewStencil = Should_WriteChangeWeaponPreviewStencil();

    ComPtr<ID3D11DepthStencilState> previousDepthStencilState{};
    UINT previousStencilRef = 0;
    if (writeChangeWeaponPreviewStencil)
    {
        _context->OMGetDepthStencilState(previousDepthStencilState.GetAddressOf(), &previousStencilRef);
        CHECK_FAILED_THROTTLED(GAME->Bind_PlayerStencilWriteState(false), 60, E_FAIL);
    }

    // slot 0은 점 하나, slot 1은 compute가 만든 segment별 instance data다.
    Buffer* vertexBuffers[]{ _pointVB.Get(), _instanceBuffer.Get() };
    const uint32 strides[]{ sizeof(Vec3), sizeof(TrailInstanceVertex) };
    const uint32 offsets[]{ 0u, 0u };

    _context->IASetVertexBuffers(0, 2, vertexBuffers, strides, offsets);
    _context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    // 점 하나를 segment 수만큼 instancing하고, geometry shader가 instance마다 quad로 펼친다.
    // segment 수는 CPU가 render sample을 만들 때 정해지므로 indirect args 없이 직접 넘긴다.
    _context->DrawInstanced(1, _drawSegmentCount, 0, 0);

    if (writeChangeWeaponPreviewStencil)
        _context->OMSetDepthStencilState(previousDepthStencilState.Get(), previousStencilRef);

    return S_OK;
}

HRESULT ComputeTrailEmitter::Reset_ForEffectReplay()
{
    Resample_SegmentLifetime();
    _history.clear();
    _drawSegmentCount = 0u;
    _materialElapsedTime = 0.f;
    _visibleTrailLength = 1.f;
    _sampleSerialCounter = 0u;

    return S_OK;
}

bool ComputeTrailEmitter::Is_EffectFinished() const
{
    return false;
}

void ComputeTrailEmitter::Bind_TrailSampleProvider(const Weak<IEffectTrailSampleProvider>& provider)
{
    _desc.sampleProvider = provider;
}

HRESULT ComputeTrailEmitter::Ready_Components()
{
    CHECK_FAILED(Add_Component(ETOI(LevelType::Static), String::ToWString(Resolve_ShaderId()), _shader), E_FAIL);
    CHECK_FAILED(Add_Component(ETOI(LevelType::Static), String::ToWString(kTrailComputeShaderId), _computeShader), E_FAIL);
    CHECK_FAILED(Ready_Textures(), E_FAIL);
    CHECK_FAILED(Ready_DrawBuffers(), E_FAIL);
    CHECK_FAILED(Ready_ComputeBuffers(), E_FAIL);
    return S_OK;
}

HRESULT ComputeTrailEmitter::Ready_Textures()
{
    const auto& material = _desc.material;

    wstring mainTexturePath =
        EffectTexturePath::Resolve_WithWarning("ComputeTrailEmitter", "main", material.mainTextureGuid, material.mainTexturePath);
    if (mainTexturePath.empty())
        mainTexturePath = EffectTexturePath::Resolve_ByPath(kFallbackTexturePath);

    if (mainTexturePath.empty())
    {
        LOG_ERROR("ComputeTrailEmitter fallback texture resolve failed. fallbackPath='{}'.", kFallbackTexturePath);
        return E_FAIL;
    }

    _mainTexture = Texture::Create(_device, _context, mainTexturePath.c_str(), 1);
    CHECK_NULL(_mainTexture, E_FAIL);

    _noiseTexture = Create_OptionalTexture("noise", material.noiseTextureGuid, material.noiseTexturePath);
    _maskTexture = Create_OptionalTexture("mask", material.maskTextureGuid, material.maskTexturePath);
    if (Is_DistortionFamily())
        _flowTexture = Create_OptionalTexture("flow", material.flowTextureGuid, material.flowTexturePath);

    return S_OK;
}

Shared<Texture> ComputeTrailEmitter::Create_OptionalTexture(const char* slotName, const string& textureGuid, const string& texturePath) const
{
    if (textureGuid.empty() && texturePath.empty())
        return nullptr;

    const wstring resolvedPath = EffectTexturePath::Resolve_WithWarning("ComputeTrailEmitter", slotName, textureGuid, texturePath);
    if (resolvedPath.empty())
        return nullptr;

    Shared<Texture> texture = Texture::Create(_device, _context, resolvedPath.c_str(), 1);
    if (nullptr == texture)
        LOG_WARN("ComputeTrailEmitter {} texture create failed. resolvedPath='{}'.", slotName, String::ToString(resolvedPath));

    return texture;
}

HRESULT ComputeTrailEmitter::Ready_DrawBuffers()
{
    const uint32 maxRenderSegmentCount = Compute_MaxRenderSegmentCount();
    const Vec3 point{};
    D3D11_BUFFER_DESC vbDesc{};
    vbDesc.ByteWidth = sizeof(Vec3);
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData{};
    vbData.pSysMem = &point;
    CHECK_FAILED(_device->CreateBuffer(&vbDesc, &vbData, _pointVB.GetAddressOf()), E_FAIL);

    // CopyResource 대상이므로 _computeOutput과 byte 크기가 같아야 한다.
    D3D11_BUFFER_DESC instanceDesc{};
    instanceDesc.ByteWidth = sizeof(TrailInstanceVertex) * maxRenderSegmentCount;
    instanceDesc.Usage = D3D11_USAGE_DEFAULT;
    instanceDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    CHECK_FAILED(_device->CreateBuffer(&instanceDesc, nullptr, _instanceBuffer.GetAddressOf()), E_FAIL);

    return S_OK;
}

HRESULT ComputeTrailEmitter::Ready_ComputeBuffers()
{
    const uint32 maxSegmentCount = Compute_MaxRenderSegmentCount();
    _historyInput = ComputeStructuredBuffer::Create(
        _device,
        _context,
        sizeof(TrailSamplePayload),
        maxSegmentCount + 1u
    );
    CHECK_NULL(_historyInput, E_FAIL);

    _computeOutput = ComputeStructuredBuffer::Create(
        _device,
        _context,
        sizeof(TrailInstanceVertex),
        maxSegmentCount
    );
    CHECK_NULL(_computeOutput, E_FAIL);

    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(TrailComputeParams);
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    CHECK_FAILED(_device->CreateBuffer(&cbDesc, nullptr, _computeConstantBuffer.GetAddressOf()), E_FAIL);

    return S_OK;
}

void ComputeTrailEmitter::Update_History(float timeDelta)
{
    if (timeDelta <= 0.f)
        return;

    for (TrailHistorySample& sample : _history)
        sample.age += timeDelta;

    EffectTrailSample trailSample{};
    const Shared<IEffectTrailSampleProvider> provider = _desc.sampleProvider.lock();
    const bool sampleAccepted = provider != nullptr && provider->Try_GetTrailSample(trailSample);
    if (sampleAccepted)
        Insert_TrailSamplesForFrame(trailSample);

    if (provider == nullptr)
    {
        LOG_WARN_THROTTLED(
            120,
            "ComputeTrailEmitter has no trail sample provider. history={}, drawSegments={}. Enable Trail Preview and verify preview weapon visibility.",
            static_cast<uint32>(_history.size()),
            _drawSegmentCount
        );
    }

    // 새 샘플이 오지 않는데 보이는 샘플이 둘 이하로 줄면 남은 이력을 버린다
    // 그릴 구간 수는 바로 뒤 Dispatch_Compute가 이력을 보고 다시 정한다
    const uint32 visibleSampleCount = Prune_HistoryForVisibleControl();
    if (!sampleAccepted && visibleSampleCount <= 2u)
        _history.clear();
}

uint32 ComputeTrailEmitter::Count_VisibleHistorySamples() const
{
    uint32 visibleCount = 0u;
    for (const TrailHistorySample& sample : _history)
    {
        if (sample.age >= _desc.segmentLifetime)
            break;

        ++visibleCount;
    }

    return visibleCount;
}

uint32 ComputeTrailEmitter::Prune_HistoryForVisibleControl()
{
    const uint32 visibleCount = Count_VisibleHistorySamples();
    if (visibleCount == 0u)
    {
        _history.clear();
        return 0u;
    }

    // 수명이 끝난 sample 중 가장 최근 것 하나는 남긴다. 마지막 visible 구간의 curve 제어점(p3)으로 쓰인다.
    // visible sample이 상한을 넘으면 오래된 쪽부터 잘라 상한에 맞춘다.
    const uint32 maxVisibleCount = _desc.historyCount;
    const uint32 keepCount = visibleCount > maxVisibleCount ? maxVisibleCount : visibleCount + 1u;

    if (_history.size() > keepCount)
        _history.resize(keepCount);

    return min(visibleCount, maxVisibleCount);
}

uint32 ComputeTrailEmitter::Compute_MaxRenderSegmentCount() const
{
    const uint32 maxIntervalSubdivision = max(1u, _desc.curveSubdivision);
    return max(1u, (_desc.historyCount - 1u) * maxIntervalSubdivision);
}

void ComputeTrailEmitter::Insert_TrailSamplesForFrame(const EffectTrailSample& trailSample)
{
    if (!_desc.spawnPerUnit.enabled || _history.empty())
    {
        Insert_TrailSample(trailSample, 0.f);
        return;
    }

    // 아래에서 이력 앞에 샘플을 넣으면 참조가 무효가 되므로 복사해 둔다
    const TrailHistorySample previousHead = _history.front();
    const float motionDistance = Compute_TrailMotionDistance(previousHead.sample, trailSample);
    if (motionDistance < _desc.spawnPerUnit.movementTolerance)
        return;

    // 순간이동 판정은 tip 흔들림을 배제하도록 center 이동량만 사용한다.
    const float centerDistance = Compute_TrailCenterDistance(previousHead.sample, trailSample);
    if (_desc.spawnPerUnit.maxFrameDistance > 0.f &&
        centerDistance > _desc.spawnPerUnit.maxFrameDistance)
    {
        _history.clear();
        Insert_TrailSample(trailSample, 0.f);
        return;
    }

    const float sampleDensity = _desc.spawnPerUnit.spawnPerUnit / _desc.spawnPerUnit.unitScalar;
    if (sampleDensity <= 0.f)
    {
        Insert_TrailSample(trailSample, 0.f);
        return;
    }

    const uint32 stepCount = min(
        max(1u, static_cast<uint32>(ceilf(motionDistance * sampleDensity))),
        kMaxSpawnPerUnitFrameSamples
    );

    for (uint32 step = 1u; step <= stepCount; ++step)
    {
        const float ratio = static_cast<float>(step) / static_cast<float>(stepCount);
        const EffectTrailSample interpolatedSample = Lerp_TrailSample(previousHead.sample, trailSample, ratio);
        const float interpolatedAge = previousHead.age * (1.f - ratio);
        Insert_TrailSample(interpolatedSample, interpolatedAge);
    }
}

void ComputeTrailEmitter::Insert_TrailSample(const EffectTrailSample& trailSample, float age)
{
    _history.push_front(TrailHistorySample{ trailSample, max(0.f, age), _sampleSerialCounter++ });
}

void ComputeTrailEmitter::Build_RenderSamples(uint32 visibleCount)
{
    _renderSamples.clear();
    if (visibleCount < 2u)
        return;

    // curve는 구간 양옆 sample까지 읽는다. visible 범위 바로 뒤 제어 sample까지 한 번씩만 보정해 둔다.
    const uint32 controlCount = min(visibleCount + 1u, static_cast<uint32>(_history.size()));
    _smoothedHistory.resize(controlCount);
    for (uint32 index = 0; index < controlCount; ++index)
        _smoothedHistory[index] = Build_SmoothedHistorySample(index);

    _renderSamples.push_back(TrailRenderSample{ _smoothedHistory.front(), _history.front().age, 0.f, _history.front().serial });

    const uint32 maxIntervalSubdivision = max(1u, _desc.curveSubdivision);
    for (uint32 index = 0; index + 1u < visibleCount; ++index)
    {
        // Catmull-Rom은 p1~p2 구간을 그리고 p0, p3은 양 끝 기울기를 정한다. 끝 구간은 가장자리 sample을 겹쳐 쓴다.
        const EffectTrailSample& p0 = _smoothedHistory[index > 0u ? index - 1u : index];
        const EffectTrailSample& p1 = _smoothedHistory[index];
        const EffectTrailSample& p2 = _smoothedHistory[index + 1u];
        const EffectTrailSample& p3 = _smoothedHistory[min(index + 2u, controlCount - 1u)];

        // 구간이 길수록 더 잘게 나누되 curveSubdivision을 넘지 않는다.
        const float centerDistance = Compute_TrailCenterDistance(p1, p2);
        const uint32 stepCount = min(
            max(1u, static_cast<uint32>(ceilf(centerDistance / _desc.sampleSpacing))),
            maxIntervalSubdivision
        );

        for (uint32 step = 1u; step <= stepCount; ++step)
        {
            const float ratio = static_cast<float>(step) / static_cast<float>(stepCount);
            TrailRenderSample renderSample{};
            renderSample.sample = Catmull_RomTrailSample(p0, p1, p2, p3, ratio);
            renderSample.age = _history[index].age + (_history[index + 1u].age - _history[index].age) * ratio;
            renderSample.serial = _history[index].serial;
            _renderSamples.push_back(renderSample);
        }
    }

    // head부터의 누적 거리. trail 길이 방향 UV와 maxTrailLength fade가 이 값을 쓴다.
    for (size_t index = 1; index < _renderSamples.size(); ++index)
    {
        const float segmentDistance = Compute_TrailCenterDistance(
            _renderSamples[index - 1].sample,
            _renderSamples[index].sample
        );
        _renderSamples[index].distanceFromHead = _renderSamples[index - 1].distanceFromHead + segmentDistance;
    }
}

EffectTrailSample ComputeTrailEmitter::Build_SmoothedHistorySample(uint32 sampleIndex) const
{
    if (!_desc.smoothTangent || sampleIndex == 0u || sampleIndex + 1u >= _history.size())
        return _history[sampleIndex].sample;

    const EffectTrailSample& newer = _history[sampleIndex - 1u].sample;
    const EffectTrailSample& current = _history[sampleIndex].sample;
    const EffectTrailSample& older = _history[sampleIndex + 1u].sample;

    EffectTrailSample smoothed{};
    smoothed.baseWorldPosition =
        newer.baseWorldPosition * kSmoothSampleSideWeight +
        current.baseWorldPosition * (1.f - kSmoothSampleSideWeight * 2.f) +
        older.baseWorldPosition * kSmoothSampleSideWeight;

    smoothed.tipWorldPosition =
        newer.tipWorldPosition * kSmoothSampleSideWeight +
        current.tipWorldPosition * (1.f - kSmoothSampleSideWeight * 2.f) +
        older.tipWorldPosition * kSmoothSampleSideWeight;

    return smoothed;
}

HRESULT ComputeTrailEmitter::Dispatch_Compute()
{
    Build_RenderSamples(Count_VisibleHistorySamples());

    // render sample N개는 segment N-1개를 만든다. 그릴 것이 없으면 Late_Update가 render 등록을 건너뛴다.
    if (_renderSamples.size() < 2)
    {
        _drawSegmentCount = 0;
        return S_OK;
    }

    _drawSegmentCount = static_cast<uint32>(_renderSamples.size() - 1u);

    CHECK_FAILED(Update_ComputeInput(), E_FAIL);
    CHECK_FAILED(Update_ComputeConstants(), E_FAIL);
    CHECK_FAILED(_computeShader->Bind_SRV(0, _historyInput->Get_SRV()), E_FAIL);
    CHECK_FAILED(_computeShader->Bind_UAV(0, _computeOutput->Get_UAV()), E_FAIL);
    CHECK_FAILED(_computeShader->Bind_ConstantBuffer(0, _computeConstantBuffer.Get()), E_FAIL);

    // thread 하나가 segment 하나를 맡는다. numthreads(64)에 맞춰 group 수를 올림한다.
    CHECK_FAILED(_computeShader->Dispatch((_drawSegmentCount + kThreadCountX - 1u) / kThreadCountX, 1, 1), E_FAIL);

    // structured buffer는 vertex buffer로 묶을 수 없으므로 같은 크기의 instance buffer로 GPU 안에서 복사한다.
    _context->CopyResource(_instanceBuffer.Get(), _computeOutput->Get_Buffer());
    return S_OK;
}

HRESULT ComputeTrailEmitter::Update_ComputeInput()
{
    const float totalTrailLength = _renderSamples.back().distanceFromHead;
    _visibleTrailLength = max(
        0.0001f,
        _desc.maxTrailLength > 0.f ? min(totalTrailLength, _desc.maxTrailLength) : totalTrailLength
    );

    _samplePayloads.clear();

    for (const TrailRenderSample& renderSample : _renderSamples)
    {
        TrailSamplePayload payload{};
        payload.baseWorldPosition = Vec4(
            renderSample.sample.baseWorldPosition.x,
            renderSample.sample.baseWorldPosition.y,
            renderSample.sample.baseWorldPosition.z,
            1.f
        );
        payload.tipWorldPosition = Vec4(
            renderSample.sample.tipWorldPosition.x,
            renderSample.sample.tipWorldPosition.y,
            renderSample.sample.tipWorldPosition.z,
            1.f
        );
        payload.sampleParams = Vec4(renderSample.age, renderSample.distanceFromHead, 0.f, 0.f);
        const Vec3 coreColorRgb = Sample_ParticleLifeCoreColorRgbUniformModulation(
            _desc.material.coreColorRgbModulation,
            Vec3{
                _desc.material.coreEmissive.coreColor.x,
                _desc.material.coreEmissive.coreColor.y,
                _desc.material.coreEmissive.coreColor.z
            },
            _effectPlaybackSeed,
            renderSample.serial
        );
        payload.coreColorRgb = Vec4(coreColorRgb.x, coreColorRgb.y, coreColorRgb.z, 0.f);
        _samplePayloads.push_back(payload);
    }

    return _historyInput->Update_Data(_samplePayloads.data(), static_cast<uint32>(_samplePayloads.size()));
}

HRESULT ComputeTrailEmitter::Update_ComputeConstants()
{
    TrailComputeParams params{};
    params.segmentCount = _drawSegmentCount;
    params.segmentLifetime = _desc.segmentLifetime;
    params.width = _desc.width;
    params.sideFade = _desc.sideFade;
    params.startColor = EmitterMath::Average_Color(_desc.initialColor.startColorMin, _desc.initialColor.startColorMax);
    params.endColor = EmitterMath::Average_Color(_desc.colorOverLife.endColorMin, _desc.colorOverLife.endColorMax);
    const PointParticleColorOverLifeCurveDesc& colorCurve = _desc.colorOverLife.curve;
    params.colorOverLifeCurveParams = Vec4{
        static_cast<float>(max(1u, min(::Engine::kEffectDistributionCurveMaxKeys, colorCurve.colorCurveKeyCount))),
        static_cast<float>(max(1u, min(::Engine::kEffectDistributionCurveMaxKeys, colorCurve.alphaCurveKeyCount))),
        colorCurve.colorCurveEnabled ? 1.f : 0.f,
        colorCurve.alphaCurveEnabled ? 1.f : 0.f
    };
    params.colorOverLifeColorCurveTimes = colorCurve.colorCurveTimes;
    params.colorOverLifeColorCurveTimesBlock1 = colorCurve.colorCurveTimesBlock1;
    params.colorOverLifeColorCurveValuesR = colorCurve.colorCurveValuesR;
    params.colorOverLifeColorCurveValuesRBlock1 = colorCurve.colorCurveValuesRBlock1;
    params.colorOverLifeColorCurveValuesG = colorCurve.colorCurveValuesG;
    params.colorOverLifeColorCurveValuesGBlock1 = colorCurve.colorCurveValuesGBlock1;
    params.colorOverLifeColorCurveValuesB = colorCurve.colorCurveValuesB;
    params.colorOverLifeColorCurveValuesBBlock1 = colorCurve.colorCurveValuesBBlock1;
    params.colorOverLifeColorCurveArriveR = colorCurve.colorCurveArriveR;
    params.colorOverLifeColorCurveArriveRBlock1 = colorCurve.colorCurveArriveRBlock1;
    params.colorOverLifeColorCurveArriveG = colorCurve.colorCurveArriveG;
    params.colorOverLifeColorCurveArriveGBlock1 = colorCurve.colorCurveArriveGBlock1;
    params.colorOverLifeColorCurveArriveB = colorCurve.colorCurveArriveB;
    params.colorOverLifeColorCurveArriveBBlock1 = colorCurve.colorCurveArriveBBlock1;
    params.colorOverLifeColorCurveLeaveR = colorCurve.colorCurveLeaveR;
    params.colorOverLifeColorCurveLeaveRBlock1 = colorCurve.colorCurveLeaveRBlock1;
    params.colorOverLifeColorCurveLeaveG = colorCurve.colorCurveLeaveG;
    params.colorOverLifeColorCurveLeaveGBlock1 = colorCurve.colorCurveLeaveGBlock1;
    params.colorOverLifeColorCurveLeaveB = colorCurve.colorCurveLeaveB;
    params.colorOverLifeColorCurveLeaveBBlock1 = colorCurve.colorCurveLeaveBBlock1;
    params.colorOverLifeColorCurveModes = colorCurve.colorCurveModes;
    params.colorOverLifeColorCurveModesBlock1 = colorCurve.colorCurveModesBlock1;
    params.colorOverLifeAlphaCurveTimes = colorCurve.alphaCurveTimes;
    params.colorOverLifeAlphaCurveTimesBlock1 = colorCurve.alphaCurveTimesBlock1;
    params.colorOverLifeAlphaCurveValues = colorCurve.alphaCurveValues;
    params.colorOverLifeAlphaCurveValuesBlock1 = colorCurve.alphaCurveValuesBlock1;
    params.colorOverLifeAlphaCurveArrive = colorCurve.alphaCurveArrive;
    params.colorOverLifeAlphaCurveArriveBlock1 = colorCurve.alphaCurveArriveBlock1;
    params.colorOverLifeAlphaCurveLeave = colorCurve.alphaCurveLeave;
    params.colorOverLifeAlphaCurveLeaveBlock1 = colorCurve.alphaCurveLeaveBlock1;
    params.colorOverLifeAlphaCurveModes = colorCurve.alphaCurveModes;
    params.colorOverLifeAlphaCurveModesBlock1 = colorCurve.alphaCurveModesBlock1;
    params.sizeByLifeParams = Vec4{
        _desc.sizeByLife.multiplyXStart,
        _desc.sizeByLife.multiplyXEnd,
        _desc.sizeByLife.enabled ? 1.f : 0.f,
        0.f
    };
    params.sizeByLifeCurveTimes = _desc.sizeByLife.curveKeyTimes;
    params.sizeByLifeCurveTimesBlock1 = _desc.sizeByLife.curveKeyTimesBlock1;
    params.sizeByLifeCurveValuesX = _desc.sizeByLife.curveKeyValuesX;
    params.sizeByLifeCurveValuesXBlock1 = _desc.sizeByLife.curveKeyValuesXBlock1;
    params.sizeByLifeCurveArriveTangentsX = _desc.sizeByLife.curveKeyArriveTangentsX;
    params.sizeByLifeCurveArriveTangentsXBlock1 = _desc.sizeByLife.curveKeyArriveTangentsXBlock1;
    params.sizeByLifeCurveLeaveTangentsX = _desc.sizeByLife.curveKeyLeaveTangentsX;
    params.sizeByLifeCurveLeaveTangentsXBlock1 = _desc.sizeByLife.curveKeyLeaveTangentsXBlock1;
    params.sizeByLifeCurveModes = _desc.sizeByLife.curveKeyModes;
    params.sizeByLifeCurveModesBlock1 = _desc.sizeByLife.curveKeyModesBlock1;
    params.sizeByLifeCurveParams = Vec4{
        static_cast<float>(max(1u, min(::Engine::kEffectDistributionCurveMaxKeys, _desc.sizeByLife.curveKeyCount))),
        _desc.sizeByLife.multiplyX ? 1.f : 0.f,
        0.f,
        0.f
    };
    params.lengthParams = Vec4{ _desc.maxTrailLength, _desc.tailFadeLength, _desc.autoLifeFade ? 1.f : 0.f, 0.f };

    _context->UpdateSubresource(_computeConstantBuffer.Get(), 0, nullptr, &params, 0, 0);
    return S_OK;
}

bool ComputeTrailEmitter::Should_WriteChangeWeaponPreviewStencil() const
{
    if (!Is_ChangeWeaponPreviewActive() || Is_DistortionFamily())
        return false;

    // mask/black/distortion 보조 trail은 stencil을 쓰지 않는다. authoring에 전용 필드가 없어 emitter 이름으로 구분한다.
    for (const char* keyword : { "Mask", "mask", "Black", "black", "Distortion", "distortion" })
    {
        if (_emitterName.find(keyword) != string::npos)
            return false;
    }

    return true;
}

HRESULT ComputeTrailEmitter::Bind_ShaderResources()
{
    CHECK_FAILED(GAME->Bind_CameraCB(_shader), E_FAIL);

    if (Is_DistortionFamily())
    {
        CHECK_FAILED(Bind_DistortionResources(), E_FAIL);
        return S_OK;
    }

    CHECK_FAILED(_mainTexture->Bind_ShaderResourceView(_shader.get(), "g_MainTexture", 0), E_FAIL);

    if (nullptr != _noiseTexture)
        CHECK_FAILED(_noiseTexture->Bind_ShaderResourceView(_shader.get(), "g_NoiseTexture", 0), E_FAIL);
    else
        CHECK_FAILED(_shader->Bind_SRV("g_NoiseTexture", nullptr), E_FAIL);

    if (nullptr != _maskTexture)
        CHECK_FAILED(_maskTexture->Bind_ShaderResourceView(_shader.get(), "g_MaskTexture", 0), E_FAIL);
    else
        CHECK_FAILED(_shader->Bind_SRV("g_MaskTexture", nullptr), E_FAIL);

    const float emitterPhase = Client::Compute_MaterialScalarModulationPhase(_materialElapsedTime, _desc.playback.duration);
    const EffectRequiredMaterialRuntimeDesc material =
        Resolve_EmitterTimeMaterialUniformParameterModulation(_desc.material, emitterPhase, _effectPlaybackSeed);

    CHECK_FAILED(_shader->Bind_RawValue("g_Tint", &material.tint, sizeof(Vec4)), E_FAIL);

    const Vec4 effectTrailParams = Vec4(
        material.intensity,
        max(material.opacityPower, 0.0001f),
        material.noiseStrength,
        nullptr != _noiseTexture ? 1.f : 0.f
    );
    const Vec4 effectTrailAlphaParams = Vec4(
        clamp(material.alphaCutoff, 0.f, 1.f),
        clamp(material.alphaErosion, 0.f, 1.f),
        nullptr != _maskTexture ? 1.f : 0.f,
        clamp(material.alphaMultiplier, 0.f, 1.f)
    );
    const Vec4 effectTrailMainUVParams = Vec4(
        material.mainUVScale.x,
        material.mainUVScale.y,
        material.mainUVScrollSpeed.x,
        material.mainUVScrollSpeed.y
    );
    const Vec4 effectTrailNoiseUVParams = Vec4(
        material.noiseUVScale.x,
        material.noiseUVScale.y,
        material.noiseUVScrollSpeed.x,
        material.noiseUVScrollSpeed.y
    );
    const Vec4 effectTrailMaskUVParams = Vec4(
        material.maskUVScale.x,
        material.maskUVScale.y,
        material.maskUVScrollSpeed.x,
        material.maskUVScrollSpeed.y
    );
    const Vec4 effectTrailUVOffsetParams = Vec4(
        material.mainUVOffset.x,
        material.mainUVOffset.y,
        material.noiseUVOffset.x,
        material.noiseUVOffset.y
    );
    const Vec4 effectTrailMaskUVOffsetParams = Vec4(
        material.maskUVOffset.x,
        material.maskUVOffset.y,
        0.f,
        0.f
    );
    const Vec4 effectTrailUVPolicyParams = Vec4(
        _visibleTrailLength,
        max(_desc.uvTiling, 0.0001f),
        0.f,
        0.f
    );
    const Vec4 effectTrailUVModeParams = Vec4(
        static_cast<float>(static_cast<uint32>(material.mainUVTilingMode)),
        static_cast<float>(static_cast<uint32>(material.noiseUVTilingMode)),
        static_cast<float>(static_cast<uint32>(material.maskUVTilingMode)),
        0.f
    );
    const Vec4 effectTrailUVAxisPolicyParams = Vec4(
        static_cast<float>(static_cast<uint32>(material.mainUVPolicy.uPolicy)),
        static_cast<float>(static_cast<uint32>(material.mainUVPolicy.vPolicy)),
        static_cast<float>(static_cast<uint32>(material.noiseUVPolicy.uPolicy)),
        static_cast<float>(static_cast<uint32>(material.noiseUVPolicy.vPolicy))
    );
    const Vec4 effectTrailMaskUVAxisPolicyParams = Vec4(
        static_cast<float>(static_cast<uint32>(material.maskUVPolicy.uPolicy)),
        static_cast<float>(static_cast<uint32>(material.maskUVPolicy.vPolicy)),
        0.f,
        0.f
    );
    const Vec4 effectTrailUVRotationParams = Vec4(
        static_cast<float>(static_cast<uint32>(material.mainUVRotation)),
        static_cast<float>(static_cast<uint32>(material.noiseUVRotation)),
        static_cast<float>(static_cast<uint32>(material.maskUVRotation)),
        0.f
    );
    const Vec4 effectTrailSourceParams = Vec4(
        static_cast<float>(Resolve_MaterialSourceIndex(material.noiseSource)),
        static_cast<float>(Resolve_MaterialSourceIndex(material.maskSource)),
        material.noiseInvert ? 1.f : 0.f,
        material.maskInvert ? 1.f : 0.f
    );
    const int opacitySourceIndex = Resolve_MaterialSourceIndex(_desc.material.opacitySource);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailParams", &effectTrailParams, sizeof(effectTrailParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailAlphaParams", &effectTrailAlphaParams, sizeof(effectTrailAlphaParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailMainUVParams", &effectTrailMainUVParams, sizeof(effectTrailMainUVParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailNoiseUVParams", &effectTrailNoiseUVParams, sizeof(effectTrailNoiseUVParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailMaskUVParams", &effectTrailMaskUVParams, sizeof(effectTrailMaskUVParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVOffsetParams", &effectTrailUVOffsetParams, sizeof(effectTrailUVOffsetParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailMaskUVOffsetParams", &effectTrailMaskUVOffsetParams, sizeof(effectTrailMaskUVOffsetParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVPolicyParams", &effectTrailUVPolicyParams, sizeof(effectTrailUVPolicyParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVModeParams", &effectTrailUVModeParams, sizeof(effectTrailUVModeParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVAxisPolicyParams", &effectTrailUVAxisPolicyParams, sizeof(effectTrailUVAxisPolicyParams)), E_FAIL);
    CHECK_FAILED(
        _shader->Bind_RawValue("g_EffectTrailMaskUVAxisPolicyParams", &effectTrailMaskUVAxisPolicyParams, sizeof(effectTrailMaskUVAxisPolicyParams)),
        E_FAIL
    );
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVRotationParams", &effectTrailUVRotationParams, sizeof(effectTrailUVRotationParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailSourceParams", &effectTrailSourceParams, sizeof(effectTrailSourceParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailMaterialTime", &_materialElapsedTime, sizeof(_materialElapsedTime)), E_FAIL);
    CHECK_FAILED(
        Bind_MaterialScalarModulationShaderPayloadToShader(_shader.get(), material.scalarModulation, emitterPhase),
        E_FAIL
    );
    CHECK_FAILED(
        Bind_CoreColorRgbModulationShaderPayload(_shader.get(), material.coreColorRgbModulation, emitterPhase, _effectPlaybackSeed),
        E_FAIL
    );
    CHECK_FAILED(_shader->Bind_RawValue("g_OpacitySource", &opacitySourceIndex, sizeof(opacitySourceIndex)), E_FAIL);

    const EffectMaterialAdditiveContributionData& additive = _desc.material.additive;
    const EffectMaterialCoreEmissiveData& coreEmissive = _desc.material.coreEmissive;
    const Vec4 effectTrailAdditiveParams = Vec4(
        static_cast<float>(static_cast<uint32>(additive.colorSource)),
        static_cast<float>(static_cast<uint32>(additive.amountSource)),
        static_cast<float>(static_cast<uint32>(additive.coveragePolicy)),
        additive.intensityScale
    );
    const Vec4 effectTrailAdditiveFlags = Vec4(additive.blackNeutral ? 1.f : 0.f, 0.f, 0.f, 0.f);
    const Vec4 effectTrailCoreEmissiveParams = Vec4(
        coreEmissive.enabled ? 1.f : 0.f,
        coreEmissive.corePower,
        coreEmissive.coreIntensity,
        coreEmissive.outerPower
    );
    const Vec4 effectTrailCoreEmissiveColor = Vec4(
        coreEmissive.coreColor.x,
        coreEmissive.coreColor.y,
        coreEmissive.coreColor.z,
        coreEmissive.outerIntensity
    );
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailAdditiveParams", &effectTrailAdditiveParams, sizeof(effectTrailAdditiveParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailAdditiveEmissiveColor", &additive.emissiveColor, sizeof(additive.emissiveColor)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailAdditiveConstantColor", &additive.constantColor, sizeof(additive.constantColor)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailAdditiveFlags", &effectTrailAdditiveFlags, sizeof(effectTrailAdditiveFlags)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailCoreEmissiveParams", &effectTrailCoreEmissiveParams, sizeof(effectTrailCoreEmissiveParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailCoreEmissiveColor", &effectTrailCoreEmissiveColor, sizeof(effectTrailCoreEmissiveColor)), E_FAIL);
    return S_OK;
}

HRESULT ComputeTrailEmitter::Bind_DistortionResources()
{
    const float emitterPhase = Client::Compute_MaterialScalarModulationPhase(_materialElapsedTime, _desc.playback.duration);
    const EffectRequiredMaterialRuntimeDesc material =
        Resolve_EmitterTimeMaterialUniformParameterModulation(_desc.material, emitterPhase, _effectPlaybackSeed);

    CHECK_FAILED(_mainTexture->Bind_ShaderResourceView(_shader.get(), "g_MainTexture", 0), E_FAIL);

    if (nullptr != _maskTexture)
        CHECK_FAILED(_maskTexture->Bind_ShaderResourceView(_shader.get(), "g_MaskTexture", 0), E_FAIL);
    else
        CHECK_FAILED(_shader->Bind_SRV("g_MaskTexture", nullptr), E_FAIL);

    if (nullptr != _flowTexture)
        CHECK_FAILED(_flowTexture->Bind_ShaderResourceView(_shader.get(), "g_FlowTexture", 0), E_FAIL);
    else
        CHECK_FAILED(_shader->Bind_SRV("g_FlowTexture", nullptr), E_FAIL);

    D3D11_VIEWPORT viewport{};
    uint32 viewportCount = 1u;
    _context->RSGetViewports(&viewportCount, &viewport);

    const Vec4 distortionParams(
        material.refractionIntensity,
        max(0.f, material.refractionPresence),
        nullptr != _flowTexture ? 1.f : 0.f,
        _materialElapsedTime
    );
    const Vec4 effectTrailParams(
        static_cast<float>(static_cast<uint32>(material.distortionShapeMode)),
        max(material.opacityPower, 0.0001f),
        0.f,
        0.f
    );
    const Vec4 effectTrailAlphaParams(
        clamp(material.alphaCutoff, 0.f, 1.f),
        clamp(material.alphaErosion, 0.f, 1.f),
        nullptr != _maskTexture ? 1.f : 0.f,
        clamp(material.alphaMultiplier, 0.f, 1.f)
    );
    const Vec4 effectTrailMainUVParams(
        material.mainUVScale.x,
        material.mainUVScale.y,
        material.mainUVScrollSpeed.x,
        material.mainUVScrollSpeed.y
    );
    const Vec4 effectTrailMaskUVParams(
        material.maskUVScale.x,
        material.maskUVScale.y,
        material.maskUVScrollSpeed.x,
        material.maskUVScrollSpeed.y
    );
    const Vec4 effectTrailUVOffsetParams(
        material.mainUVOffset.x,
        material.mainUVOffset.y,
        material.maskUVOffset.x,
        material.maskUVOffset.y
    );
    const Vec4 effectTrailUVPolicyParams(
        _visibleTrailLength,
        max(_desc.uvTiling, 0.0001f),
        0.f,
        0.f
    );
    const Vec4 effectTrailUVAxisPolicyParams(
        static_cast<float>(static_cast<uint32>(material.mainUVPolicy.uPolicy)),
        static_cast<float>(static_cast<uint32>(material.mainUVPolicy.vPolicy)),
        static_cast<float>(static_cast<uint32>(material.maskUVPolicy.uPolicy)),
        static_cast<float>(static_cast<uint32>(material.maskUVPolicy.vPolicy))
    );
    const Vec4 effectTrailUVRotationParams(
        static_cast<float>(static_cast<uint32>(material.mainUVRotation)),
        static_cast<float>(static_cast<uint32>(material.maskUVRotation)),
        0.f,
        0.f
    );
    const Vec4 effectTrailSourceParams(
        static_cast<float>(Resolve_MaterialSourceIndex(material.maskSource)),
        material.maskInvert ? 1.f : 0.f,
        0.f,
        0.f
    );
    const Vec4 distortionScreenSize(max(1.f, viewport.Width), max(1.f, viewport.Height), 0.f, 0.f);
    const float flowUVTilingMode = static_cast<float>(static_cast<uint32>(material.flowUVTilingMode));
    const float flowUVRotation = static_cast<float>(static_cast<uint32>(material.flowUVRotation));
    const int opacitySourceIndex = Resolve_MaterialSourceIndex(_desc.material.opacitySource);
    const Vec2 flowUVPolicyParams(
        static_cast<float>(static_cast<uint32>(material.flowUVPolicy.uPolicy)),
        static_cast<float>(static_cast<uint32>(material.flowUVPolicy.vPolicy))
    );
    const Vec4 airSheathMapParams(
        static_cast<float>(static_cast<uint32>(material.airSheathMapInterpretation)),
        static_cast<float>(static_cast<uint32>(material.airSheathMapXSource)),
        static_cast<float>(static_cast<uint32>(material.airSheathMapYSource)),
        static_cast<float>(static_cast<uint32>(material.airSheathMapComposition))
    );
    const Vec2 airSheathMapSpaceInfluence(
        static_cast<float>(static_cast<uint32>(material.airSheathMapVectorSpace)),
        clamp(material.airSheathMapInfluence, 0.f, 1.f)
    );

    CHECK_FAILED(_shader->Bind_RawValue("g_Tint", &material.tint, sizeof(material.tint)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectDistortionParams", &distortionParams, sizeof(distortionParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailParams", &effectTrailParams, sizeof(effectTrailParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailAlphaParams", &effectTrailAlphaParams, sizeof(effectTrailAlphaParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailMainUVParams", &effectTrailMainUVParams, sizeof(effectTrailMainUVParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailMaskUVParams", &effectTrailMaskUVParams, sizeof(effectTrailMaskUVParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVOffsetParams", &effectTrailUVOffsetParams, sizeof(effectTrailUVOffsetParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVPolicyParams", &effectTrailUVPolicyParams, sizeof(effectTrailUVPolicyParams)), E_FAIL);
    CHECK_FAILED(
        _shader->Bind_RawValue("g_EffectTrailUVAxisPolicyParams", &effectTrailUVAxisPolicyParams, sizeof(effectTrailUVAxisPolicyParams)),
        E_FAIL
    );
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailUVRotationParams", &effectTrailUVRotationParams, sizeof(effectTrailUVRotationParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectTrailSourceParams", &effectTrailSourceParams, sizeof(effectTrailSourceParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_DistortionScreenSize", &distortionScreenSize, sizeof(distortionScreenSize)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_FlowUVPolicyParams", &flowUVPolicyParams, sizeof(flowUVPolicyParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_FlowUVScale", &material.flowUVScale, sizeof(material.flowUVScale)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_FlowUVOffset", &material.flowUVOffset, sizeof(material.flowUVOffset)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_FlowUVScrollSpeed", &material.flowUVScrollSpeed, sizeof(material.flowUVScrollSpeed)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectAirSheathMapParams", &airSheathMapParams, sizeof(airSheathMapParams)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_EffectAirSheathMapSpaceInfluence", &airSheathMapSpaceInfluence, sizeof(airSheathMapSpaceInfluence)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_FlowUVTilingMode", &flowUVTilingMode, sizeof(flowUVTilingMode)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_FlowUVRotation", &flowUVRotation, sizeof(flowUVRotation)), E_FAIL);
    CHECK_FAILED(_shader->Bind_RawValue("g_OpacitySource", &opacitySourceIndex, sizeof(opacitySourceIndex)), E_FAIL);
    CHECK_FAILED(Bind_MaterialScalarModulationShaderPayloadToShader(_shader.get(), material.scalarModulation, emitterPhase), E_FAIL);

    return S_OK;
}

uint32 ComputeTrailEmitter::Resolve_BlendPassIndex() const
{
    return _desc.material.blendMode == EffectMaterialBlendMode::Additive ? 1u : 0u;
}

bool ComputeTrailEmitter::Is_DistortionFamily() const
{
    return _desc.material.materialFamily == EffectMaterialFamily::SpriteDistortion;
}

RenderGroup ComputeTrailEmitter::Resolve_RenderGroup() const
{
    if (_desc.renderLayerOverride == EffectEmitterRenderLayerOverride::UIEffect)
        return RenderGroup::UIEffect;

    return Is_DistortionFamily() ? RenderGroup::Distortion : RenderGroup::Blend;
}

const char* ComputeTrailEmitter::Resolve_ShaderId() const
{
    return Is_DistortionFamily() ? kTrailDistortionShaderId : kTrailShaderId;
}

uint32 ComputeTrailEmitter::Resolve_ShaderPassIndex() const
{
    return Is_DistortionFamily() ? 0u : Resolve_BlendPassIndex();
}

void ComputeTrailEmitter::Resample_SegmentLifetime()
{
    if (!_desc.useLifetimeSegmentLifetime)
    {
        _desc.segmentLifetime = max(1e-3f, _desc.segmentLifetime);
        return;
    }

    const float lifeMin = max(1e-3f, min(_desc.lifetime.lifeTime.x, _desc.lifetime.lifeTime.y));
    const float lifeMax = max(lifeMin, max(_desc.lifetime.lifeTime.x, _desc.lifetime.lifeTime.y));
    if (lifeMin == lifeMax)
    {
        _desc.segmentLifetime = lifeMin;
        return;
    }

    const uint32 seed =
        EffectSeed::Resolve_SeedSalt(_desc.lifetimeSeed, _effectPlaybackSeed) +
        1301u;
    _desc.segmentLifetime = lerp(lifeMin, lifeMax, EffectSeed::Hash01(seed));
}

Shared<ComputeTrailEmitter> ComputeTrailEmitter::Create(const ComPtr<Device>& device, const ComPtr<Context>& context)
{
    auto instance = make_shared<ComputeTrailEmitter>(device, context);

    if (FAILED(instance->Initialize_Prototype()))
    {
        LOG_CRITICAL("Failed to Create : ComputeTrailEmitter");
        return nullptr;
    }

    return instance;
}

Shared<GameObject> ComputeTrailEmitter::Clone(void* arg)
{
    auto instance = make_shared<ComputeTrailEmitter>(*this);

    if (FAILED(instance->Initialize(arg)))
    {
        LOG_CRITICAL("Failed to Clone : ComputeTrailEmitter");
        MSG_BOX("Failed to Clone : ComputeTrailEmitter");
        return nullptr;
    }

    return instance;
}

void ComputeTrailEmitter::Free()
{
    _shader.reset();
    _computeShader.reset();
    _mainTexture.reset();
    _noiseTexture.reset();
    _maskTexture.reset();
    _flowTexture.reset();

    _pointVB.Reset();
    _instanceBuffer.Reset();
    _computeConstantBuffer.Reset();

    _historyInput.reset();
    _computeOutput.reset();

    _desc = {};

    __super::Free();
}
