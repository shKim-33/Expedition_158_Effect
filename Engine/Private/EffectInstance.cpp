#include "EffectInstance.h"

#include "EffectEmitterFactory.h"

namespace
{
constexpr float kMaxPlaybackSpeed{ 10.f };

uint32 Generate_EffectPlaybackSeed()
{
    static uint32 state{ 0x9E3779B9u };
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state != 0u ? state : 0xA341316Cu;
}

// 같은 프레임의 첫 요청만 원래 대상에 묻고, 나머지 요청에는 그 결과를 돌려준다
// frameSerial은 EffectInstance가 갱신할 때마다 올리는 값을 가리킨다
template <typename TProvider, typename TSample, bool (TProvider::*Query)(TSample&) const>
class FrameSampleCache final
{
public:
    FrameSampleCache(Weak<TProvider> sourceProvider, const uint64* frameSerial)
        : _sourceProvider(move(sourceProvider))
        , _frameSerial(frameSerial)
    {
    }

    bool Get(TSample& outSample)
    {
        if (!_hasCachedFrame || _cachedFrameSerial != *_frameSerial)
        {
            _cachedFrameSerial = *_frameSerial;
            _hasCachedFrame = true;

            const Shared<TProvider> sourceProvider = _sourceProvider.lock();
            _cachedResult = sourceProvider != nullptr && (sourceProvider.get()->*Query)(_cachedSample);
        }

        if (!_cachedResult)
            return false;

        outSample = _cachedSample;
        return true;
    }

private:
    Weak<TProvider> _sourceProvider{};
    const uint64* _frameSerial{};
    uint64 _cachedFrameSerial{};
    bool _hasCachedFrame{};
    bool _cachedResult{};
    TSample _cachedSample{};
};

class SharedTrailSampleProvider final : public IEffectTrailSampleProvider
{
public:
    SharedTrailSampleProvider(Weak<IEffectTrailSampleProvider> sourceProvider, const uint64* frameSerial)
        : _cache(move(sourceProvider), frameSerial)
    {
    }

    bool Try_GetTrailSample(EffectTrailSample& outSample) const override
    {
        return _cache.Get(outSample);
    }

private:
    mutable FrameSampleCache<IEffectTrailSampleProvider, EffectTrailSample, &IEffectTrailSampleProvider::Try_GetTrailSample> _cache;
};

class SharedSourcePointSampleProvider final : public IEffectSourcePointSampleProvider
{
public:
    SharedSourcePointSampleProvider(Weak<IEffectSourcePointSampleProvider> sourceProvider, const uint64* frameSerial)
        : _cache(move(sourceProvider), frameSerial)
    {
    }

    bool Try_GetSourcePointSample(EffectSourcePointSample& outSample) const override
    {
        return _cache.Get(outSample);
    }

private:
    mutable FrameSampleCache<
        IEffectSourcePointSampleProvider,
        EffectSourcePointSample,
        &IEffectSourcePointSampleProvider::Try_GetSourcePointSample> _cache;
};
}

IMPLEMENT_REFLECTION(EffectInstance)
{
    auto& info = GetStaticReflectionInfo();
    info.properties.clear();
    info.displayName = "EffectInstance";
    info.category = "Effect";
    PROPERTY_BOOL("Loop", _loop);
    return true;
}

EffectInstance::EffectInstance(const ComPtr<Device>& device, const ComPtr<Context>& context)
    : GameObject{ device, context }
{
}

EffectInstance::EffectInstance(const EffectInstance& prototype)
    : GameObject{ prototype }
{
}

EffectInstance::~EffectInstance()
{
    Free();
}

HRESULT EffectInstance::Initialize(void* arg)
{
    if (nullptr != arg)
        _desc = *static_cast<EffectInstanceDesc*>(arg);

    _effectPlaybackSeed = Generate_EffectPlaybackSeed();

    CHECK_FAILED(__super::Initialize(&_desc), E_FAIL);
    CHECK_FAILED(Ready_Emitters(), E_FAIL);

    return S_OK;
}

void EffectInstance::BeginPlay()
{
    __super::BeginPlay();

    for (const Shared<EffectEmitter>& emitter : _emitters)
        (void)emitter->Try_BeginPlay();

    (void)Play();
}

void EffectInstance::Priority_Update(float timeDelta)
{
    if (!Is_Playing())
        return;

    Sync_Emitters();

    // 일시정지 중에도 위치와 보임 여부는 맞추고 이미터의 시간만 멈춘다
    if (_isPlaybackPaused)
        return;

    const float effectTimeDelta = timeDelta * _playbackSpeed;
    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Priority_Update(effectTimeDelta);
}

void EffectInstance::Update(float timeDelta)
{
    if (!Is_Playing())
        return;

    Sync_Emitters();

    if (_isPlaybackPaused)
        return;

    ++_sharedHistoryFrameSerial;

    const float effectTimeDelta = timeDelta * _playbackSpeed;
    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Update(effectTimeDelta);
}

void EffectInstance::Late_Update(float timeDelta)
{
    if (!Is_Playing())
    {
        Restart_LoopIfNeeded();
        return;
    }

    Sync_Emitters();

    // 일시정지 중에는 시간 0으로 불러 그리기 등록만 유지한다
    const float effectTimeDelta = _isPlaybackPaused ? 0.f : timeDelta * _playbackSpeed;
    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Late_Update(effectTimeDelta);

    if (_isPlaybackPaused)
        return;

    Evaluate_Finished();
    Restart_LoopIfNeeded();
}

HRESULT EffectInstance::Play()
{
    _playbackState = EffectPlaybackState::Playing;
    // 풀에서 다시 꺼냈을 때 이전 일시정지가 남지 않게 한다
    _isPlaybackPaused = false;
    Set_Visible(true);
    Sync_Emitters();

    return S_OK;
}

void EffectInstance::Stop()
{
    Bind_TrailSampleProvider({});
    Bind_SourcePointSampleProvider({});
    Bind_RibbonSourcePointSampleProvider({});
    Clear_SharedHistoryCache();
    _isPlaybackPaused = false;
    _playbackState = EffectPlaybackState::Stopped;
    Set_Visible(false);
}

HRESULT EffectInstance::Reset()
{
    _effectPlaybackSeed = Generate_EffectPlaybackSeed();
    _playbackState = EffectPlaybackState::Stopped;
    _isPlaybackPaused = false;
    Set_Visible(false);
    Set_MaterialRevealOverride(1.f, 0.f);
    ++_sharedHistoryFrameSerial;
    Sync_Emitters();

    for (const Shared<EffectEmitter>& emitter : _emitters)
    {
        emitter->Set_EffectPlaybackSeed(_effectPlaybackSeed);
        CHECK_FAILED(emitter->Reset_ForEffectReplay(), E_FAIL);
    }

    return S_OK;
}

HRESULT EffectInstance::Reload_Definition(const Shared<const EffectDefinition>& definition)
{
    CHECK_NULL(definition, E_FAIL);

    Stop();
    _desc.definition = definition;

    if (!Try_ReloadEmitters(*definition))
        CHECK_FAILED(Ready_Emitters(), E_FAIL);

    return S_OK;
}

bool EffectInstance::Is_Playing() const
{
    return EffectPlaybackState::Playing == _playbackState;
}

bool EffectInstance::Is_Finished() const
{
    return EffectPlaybackState::Finished == _playbackState;
}

void EffectInstance::Set_PlaybackSpeed(float speed)
{
    _playbackSpeed = clamp(speed, 0.f, kMaxPlaybackSpeed);
}

void EffectInstance::Set_MaterialRevealOverride(float alphaMultiplier, float alphaErosion)
{
    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Set_MaterialRevealOverride(alphaMultiplier, alphaErosion);
}

void EffectInstance::Set_MaterialTintOverride(const vector<uint32>& emitterIds, const Vec4& targetTint, float strength)
{
    const float clampedStrength = clamp(strength, 0.f, 1.f);

    for (const Shared<EffectEmitter>& emitter : _emitters)
    {
        if (!emitterIds.empty() &&
            ranges::find(emitterIds, emitter->Get_EmitterId()) == emitterIds.end())
            continue;

        emitter->Set_MaterialTintOverride(targetTint, clampedStrength);
    }
}

void EffectInstance::Bind_TrailSampleProvider(
    const Weak<IEffectTrailSampleProvider>& provider,
    const EffectHistorySourceGroupKey& sourceGroupKey)
{
    Weak<IEffectTrailSampleProvider> boundProvider = provider;
    _sharedTrailSampleProvider.reset();

    if (Is_SharedSourceHistoryEnabled() &&
        sourceGroupKey.kind == EffectHistorySourceGroupKind::TrailPairHistory &&
        provider.lock() != nullptr)
    {
        _sharedTrailSampleProvider = make_shared<SharedTrailSampleProvider>(provider, &_sharedHistoryFrameSerial);
        boundProvider = _sharedTrailSampleProvider;
    }

    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Bind_TrailSampleProvider(boundProvider);
}

void EffectInstance::Bind_SourcePointSampleProvider(
    const Weak<IEffectSourcePointSampleProvider>& provider,
    const EffectHistorySourceGroupKey& sourceGroupKey)
{
    Weak<IEffectSourcePointSampleProvider> boundProvider = provider;
    _sharedSourcePointSampleProvider.reset();

    if (Is_SharedSourceHistoryEnabled() &&
        sourceGroupKey.kind == EffectHistorySourceGroupKind::SourcePointHistory &&
        provider.lock() != nullptr)
    {
        _sharedSourcePointSampleProvider =
            make_shared<SharedSourcePointSampleProvider>(provider, &_sharedHistoryFrameSerial);
        boundProvider = _sharedSourcePointSampleProvider;
    }

    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Bind_SourcePointSampleProvider(boundProvider);
}

void EffectInstance::Bind_RibbonSourcePointSampleProvider(const Weak<IEffectSourcePointSampleProvider>& provider)
{
    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Bind_RibbonSourcePointSampleProvider(provider);
}

Shared<EffectEmitter> EffectInstance::Find_EmitterById(uint32 emitterId) const
{
    for (const Shared<EffectEmitter>& emitter : _emitters)
    {
        if (emitter->Get_EmitterId() == emitterId)
            return emitter;
    }

    return nullptr;
}

bool EffectInstance::Is_SharedSourceHistoryEnabled() const
{
    return _desc.definition != nullptr && _desc.definition->historyBudget.sharedSourceHistory;
}

void EffectInstance::Clear_SharedHistoryCache()
{
    ++_sharedHistoryFrameSerial;
    _sharedTrailSampleProvider.reset();
    _sharedSourcePointSampleProvider.reset();
}

HRESULT EffectInstance::Ready_Emitters()
{
    Clear_Emitters();

    if (nullptr == _desc.definition)
        return E_FAIL;

    const Shared<GameObject> rootOwner = GetSharedPtr<GameObject>();

    for (const EffectEmitterDefinition& emitterDefinition : _desc.definition->emitters)
    {
        if (!emitterDefinition.enabled)
            continue;

        Shared<EffectEmitter> emitter = EffectEmitterFactory::Create_EffectEmitter(emitterDefinition);
        CHECK_NULL(emitter, E_FAIL);

        EffectEmitter::AttachDesc runtimeDesc{};
        runtimeDesc.effectOwner = rootOwner;
        runtimeDesc.emitterId = emitterDefinition.id;
        runtimeDesc.emitterName = emitterDefinition.name;
        runtimeDesc.localPosition = emitterDefinition.localPosition;
        runtimeDesc.localRotationDegrees = emitterDefinition.localRotationDegrees;
        runtimeDesc.useLocalSpace = emitterDefinition.useLocalSpace;
        runtimeDesc.effectPlaybackSeed = _effectPlaybackSeed;

        CHECK_FAILED(emitter->Attach_ToEffect(runtimeDesc), E_FAIL);
        _emitters.push_back(emitter);
    }

    return S_OK;
}

bool EffectInstance::Try_ReloadEmitters(const EffectDefinition& definition)
{
    vector<const EffectEmitterDefinition*> enabledDefinitions{};
    enabledDefinitions.reserve(definition.emitters.size());
    for (const EffectEmitterDefinition& emitterDefinition : definition.emitters)
    {
        if (emitterDefinition.enabled)
            enabledDefinitions.push_back(&emitterDefinition);
    }

    if (enabledDefinitions.size() != _emitters.size())
        return false;

    for (size_t index = 0; index < enabledDefinitions.size(); ++index)
    {
        const Shared<EffectEmitter>& emitter = _emitters[index];
        const EffectEmitterDefinition& emitterDefinition = *enabledDefinitions[index];
        if (emitter->Get_EmitterId() != emitterDefinition.id)
            return false;
        if (!emitter->Can_ReloadDefinition(emitterDefinition))
            return false;
    }

    for (size_t index = 0; index < enabledDefinitions.size(); ++index)
    {
        if (FAILED(_emitters[index]->Reload_Definition(*enabledDefinitions[index])))
            return false;
    }

    return true;
}

void EffectInstance::Sync_Emitters()
{
    for (const Shared<EffectEmitter>& emitter : _emitters)
    {
        emitter->Set_Visible(Is_Visible());
        emitter->Sync_FromEffectOwner();
    }
}

void EffectInstance::Evaluate_Finished()
{
    if (_emitters.empty())
        return;

    for (const Shared<EffectEmitter>& emitter : _emitters)
    {
        if (!emitter->Is_EffectFinished())
            return;
    }

    _playbackState = EffectPlaybackState::Finished;
    Set_Visible(false);
}

void EffectInstance::Restart_LoopIfNeeded()
{
    if (!_loop || !Is_Finished())
        return;

    if (SUCCEEDED(Reset()))
        (void)Play();
}

void EffectInstance::Clear_Emitters()
{
    for (const Shared<EffectEmitter>& emitter : _emitters)
        emitter->Free();

    _emitters.clear();
}

Shared<EffectInstance> EffectInstance::Create(const ComPtr<Device>& device, const ComPtr<Context>& context)
{
    auto instance = make_shared<EffectInstance>(device, context);

    if (FAILED(instance->Initialize_Prototype()))
    {
        LOG_CRITICAL("Failed to Create : EffectInstance");
        return nullptr;
    }

    return instance;
}

Shared<GameObject> EffectInstance::Clone(void* arg)
{
    auto instance = make_shared<EffectInstance>(*this);

    if (FAILED(instance->Initialize(arg)))
    {
        LOG_CRITICAL("Failed to Clone : EffectInstance");
        MSG_BOX("Failed to Clone : EffectInstance");
        return nullptr;
    }

    return instance;
}

void EffectInstance::Free()
{
    Clear_Emitters();

    __super::Free();
}
