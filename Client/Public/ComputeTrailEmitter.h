#pragma once
#include "Client_Defines.h"
#include "EffectEmitter.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)
class ComputeShaderCom;
class ComputeStructuredBuffer;
class ShaderCom;
class Texture;
NS_END

NS_BEGIN(Client)

// 무기 궤적 같은 띠 모양 Trail 이미터
// 매 프레임 베이스·팁 두 점을 받아 이력으로 쌓고, 이력을 곡선으로 다시 나눈 뒤 compute shader로 구간마다 사각형 하나를 만든다
class ComputeTrailEmitter final : public EffectEmitter
{
    GENERATED_GAMEOBJECT(ComputeTrailEmitter, ObjectType::EffectEmitter);

public:
    ComputeTrailEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context);
    ComputeTrailEmitter(const ComputeTrailEmitter& prototype);
    ~ComputeTrailEmitter() override;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    HRESULT Reset_ForEffectReplay() override;
    bool Is_EffectFinished() const override;
    void Bind_TrailSampleProvider(const Weak<IEffectTrailSampleProvider>& provider) override;

private:
    struct TrailHistorySample
    {
        EffectTrailSample sample{};
        float age{};     // 이력에 들어온 뒤 흐른 시간
        uint32 serial{}; // 들어온 순번. 샘플마다 다른 난수를 고르는 데 쓴다
    };

    // 이력을 곡선으로 다시 나눈 점. 이웃한 두 점이 그려질 구간 하나가 된다
    struct TrailRenderSample
    {
        EffectTrailSample sample{};
        float age{};
        float distanceFromHead{}; // 가장 최근 점부터 잰 누적 길이. UV와 길이 제한에 쓴다
        uint32 serial{};
    };

    // compute shader가 읽는 입력 버퍼의 원소. HLSL 쪽 구조체와 필드 순서·크기가 같아야 한다
    struct TrailSamplePayload
    {
        Vec4 baseWorldPosition{};
        Vec4 tipWorldPosition{};
        Vec4 sampleParams{}; // x: age, y: distanceFromHead
        Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
    };

    // compute shader의 cbuffer. HLSL 쪽과 필드 순서·크기가 같아야 한다
    // 커브는 키 8개를 Vec4 둘에 나눠 담으며 *Block1이 뒤쪽 4개다
    struct TrailComputeParams
    {
        uint32 segmentCount{};
        float segmentLifetime{};
        float width{};                   // 베이스~팁 길이에 곱하는 폭 비율
        float sideFade{};                // 폭 방향 가장자리를 흐리게 하는 정도
        Vec4 startColor{};
        Vec4 endColor{};
        Vec4 colorOverLifeCurveParams{}; // x: 색 키 수, y: 알파 키 수, z: 색 커브 사용, w: 알파 커브 사용
        Vec4 colorOverLifeColorCurveTimes{};
        Vec4 colorOverLifeColorCurveTimesBlock1{};
        Vec4 colorOverLifeColorCurveValuesR{};
        Vec4 colorOverLifeColorCurveValuesRBlock1{};
        Vec4 colorOverLifeColorCurveValuesG{};
        Vec4 colorOverLifeColorCurveValuesGBlock1{};
        Vec4 colorOverLifeColorCurveValuesB{};
        Vec4 colorOverLifeColorCurveValuesBBlock1{};
        Vec4 colorOverLifeColorCurveArriveR{};
        Vec4 colorOverLifeColorCurveArriveRBlock1{};
        Vec4 colorOverLifeColorCurveArriveG{};
        Vec4 colorOverLifeColorCurveArriveGBlock1{};
        Vec4 colorOverLifeColorCurveArriveB{};
        Vec4 colorOverLifeColorCurveArriveBBlock1{};
        Vec4 colorOverLifeColorCurveLeaveR{};
        Vec4 colorOverLifeColorCurveLeaveRBlock1{};
        Vec4 colorOverLifeColorCurveLeaveG{};
        Vec4 colorOverLifeColorCurveLeaveGBlock1{};
        Vec4 colorOverLifeColorCurveLeaveB{};
        Vec4 colorOverLifeColorCurveLeaveBBlock1{};
        Vec4 colorOverLifeColorCurveModes{};
        Vec4 colorOverLifeColorCurveModesBlock1{};
        Vec4 colorOverLifeAlphaCurveTimes{};
        Vec4 colorOverLifeAlphaCurveTimesBlock1{};
        Vec4 colorOverLifeAlphaCurveValues{};
        Vec4 colorOverLifeAlphaCurveValuesBlock1{};
        Vec4 colorOverLifeAlphaCurveArrive{};
        Vec4 colorOverLifeAlphaCurveArriveBlock1{};
        Vec4 colorOverLifeAlphaCurveLeave{};
        Vec4 colorOverLifeAlphaCurveLeaveBlock1{};
        Vec4 colorOverLifeAlphaCurveModes{};
        Vec4 colorOverLifeAlphaCurveModesBlock1{};
        Vec4 sizeByLifeParams{};         // x, y: 폭 배율의 시작과 끝, z: 사용 여부
        Vec4 sizeByLifeCurveTimes{};
        Vec4 sizeByLifeCurveTimesBlock1{};
        Vec4 sizeByLifeCurveValuesX{};
        Vec4 sizeByLifeCurveValuesXBlock1{};
        Vec4 sizeByLifeCurveArriveTangentsX{};
        Vec4 sizeByLifeCurveArriveTangentsXBlock1{};
        Vec4 sizeByLifeCurveLeaveTangentsX{};
        Vec4 sizeByLifeCurveLeaveTangentsXBlock1{};
        Vec4 sizeByLifeCurveModes{};
        Vec4 sizeByLifeCurveModesBlock1{};
        Vec4 sizeByLifeCurveParams{};    // x: 키 수, y: 폭에 커브를 곱할지
        Vec4 lengthParams{};             // x: maxTrailLength, y: tailFadeLength, z: autoLifeFade
    };

    static constexpr auto kTrailShaderId{ "Shader_EffectTrail" };
    static constexpr auto kTrailDistortionShaderId{ "Shader_EffectTrailDistortion" };
    static constexpr auto kTrailComputeShaderId{ "ComputeShader_TrailStrip" };
    static constexpr auto kFallbackTexturePath{ "Effects/Textures/Shared/DefaultTexture.dds" };
    // compute shader의 numthreads.x와 같아야 한다
    static constexpr uint32 kThreadCountX{ 64 };
    static constexpr uint32 kMaxCurveSubdivision{ 32 };
    static constexpr uint32 kMaxSpawnPerUnitFrameSamples{ 64 };
    static constexpr float kSmoothSampleSideWeight{ 0.25f };

    ComputeTrailEmitterDesc _desc{};

    deque<TrailHistorySample> _history{};
    vector<EffectTrailSample> _smoothedHistory{};
    vector<TrailRenderSample> _renderSamples{};
    vector<TrailSamplePayload> _samplePayloads{};
    uint32 _drawSegmentCount{};
    float _materialElapsedTime{};
    float _visibleTrailLength{ 1.f };
    uint32 _sampleSerialCounter{};

    Shared<ShaderCom> _shader{};
    Shared<ComputeShaderCom> _computeShader{};
    Shared<Texture> _mainTexture{};
    Shared<Texture> _noiseTexture{};
    Shared<Texture> _maskTexture{};
    Shared<Texture> _flowTexture{};
    ComPtr<Buffer> _pointVB{};
    ComPtr<Buffer> _instanceBuffer{};
    ComPtr<Buffer> _computeConstantBuffer{};
    Shared<ComputeStructuredBuffer> _historyInput{};
    Shared<ComputeStructuredBuffer> _computeOutput{};

    HRESULT Ready_Components();
    HRESULT Ready_Textures();
    Shared<Texture> Create_OptionalTexture(const char* slotName, const string& textureGuid, const string& texturePath) const;
    HRESULT Ready_DrawBuffers();
    HRESULT Ready_ComputeBuffers();

    void Update_History(float timeDelta);
    uint32 Count_VisibleHistorySamples() const;
    uint32 Prune_HistoryForVisibleControl();
    uint32 Compute_MaxRenderSegmentCount() const;
    void Insert_TrailSamplesForFrame(const EffectTrailSample& trailSample);
    void Insert_TrailSample(const EffectTrailSample& trailSample, float age);
    void Build_RenderSamples(uint32 visibleCount);
    EffectTrailSample Build_SmoothedHistorySample(uint32 sampleIndex) const;

    HRESULT Dispatch_Compute();
    HRESULT Update_ComputeInput();
    HRESULT Update_ComputeConstants();
    bool Should_WriteChangeWeaponPreviewStencil() const;
    HRESULT Bind_ShaderResources();
    HRESULT Bind_DistortionResources();
    void Resample_SegmentLifetime();
    bool Is_DistortionFamily() const;
    RenderGroup Resolve_RenderGroup() const;
    const char* Resolve_ShaderId() const;
    uint32 Resolve_ShaderPassIndex() const;
    uint32 Resolve_BlendPassIndex() const;

public:
    static Shared<ComputeTrailEmitter> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
