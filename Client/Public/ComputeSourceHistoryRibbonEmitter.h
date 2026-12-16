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

// 움직이는 점이 지나간 자리를 띠로 남기는 Ribbon 이미터
// 따라갈 점은 둘 중 하나다. 이펙트를 붙인 쪽이 알려 주는 한 점(없으면 이미터 위치)이거나, 다른 이미터의 파티클들이다
// 파티클을 따라갈 때는 파티클마다 띠가 하나씩 생기며, 이 띠 하나의 상태를 lane이라 부른다
class ComputeSourceHistoryRibbonEmitter final : public EffectEmitter
{
    GENERATED_GAMEOBJECT(ComputeSourceHistoryRibbonEmitter, ObjectType::EffectEmitter);

public:
    ComputeSourceHistoryRibbonEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context);
    ComputeSourceHistoryRibbonEmitter(const ComputeSourceHistoryRibbonEmitter& prototype);
    ~ComputeSourceHistoryRibbonEmitter() override;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    HRESULT Reset_ForEffectReplay() override;
    bool Is_EffectFinished() const override;
    void Bind_RibbonSourcePointSampleProvider(const Weak<IEffectSourcePointSampleProvider>& provider) override;
    bool Try_Get_BlendSortWorldPosition(Vec3& outWorldPosition) const override;
    EffectSortPolicy Get_BlendSortPolicy() const override;
    int32 Get_BlendSortLayer() const override;
    float Get_BlendSortBias() const override;

private:
    enum class PlaybackState : uint8
    {
        Delayed,
        Emitting,  // 점을 따라가며 이력에 샘플을 쌓는다
        Draining,  // 샘플은 더 쌓지 않고, 남은 띠가 수명이 다해 사라지기를 기다린다
        Completed,
    };

    struct HistorySample
    {
        Vec3 position{};
        float age{};      // 이력에 들어온 뒤 흐른 시간
        float distance{};
        uint32 serial{};  // 들어온 순번. 샘플마다 다른 난수를 고르는 데 쓴다
    };

    // 이력을 곡선으로 다시 나눈 점. 이웃한 두 점이 그려질 구간 하나가 된다
    struct RenderSample
    {
        HistorySample sample{};
        float distanceFromHead{}; // 가장 최근 점부터 잰 누적 길이
    };

    // compute shader가 읽는 입력 버퍼의 원소. 띠의 구간 하나다. HLSL 쪽 구조체와 필드 순서·크기가 같아야 한다
    struct SegmentPayload
    {
        // 구간은 current~next이고, previous와 nextNext는 이음매가 꺾이지 않게 방향을 구하는 데 쓴다
        Vec4 previousPosition{};
        Vec4 currentPosition{};
        Vec4 nextPosition{};
        Vec4 nextNextPosition{};
        Vec4 currentSampleParams{};
        Vec4 nextSampleParams{};
        Vec4 startColor{};
        Vec4 endColor{};
        Vec4 subUVRect{ 0.f, 0.f, 1.f, 1.f };
        Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
    };

    // 다른 이미터의 파티클 하나를 따라가는 띠의 상태
    struct HistoryLane
    {
        uint32 sourceIndex{};            // 따라가는 파티클의 번호
        Vec3 currentSourcePosition{};
        Vec3 previousSourcePosition{};
        vector<HistorySample> history{}; // 맨 앞이 가장 최근 샘플이다
        float sampleIntervalAccumulator{};
        float collapseLength{ -1.f };    // 파티클이 멈춰 꼬리를 줄이는 동안의 보이는 길이. 줄이지 않을 때는 음수다
        float age{};
        float missingTime{};             // 파티클을 마지막으로 본 뒤 흐른 시간
        Vec3 headOffset{};               // 파티클 위치에서 띠 머리를 띄우는 오프셋. lane이 생길 때 한 번 뽑는다
        bool activeThisFrame{};
        bool hasPreviousSourcePosition{};
    };

    // compute shader의 cbuffer. HLSL 쪽과 필드 순서·크기가 같아야 한다
    struct RibbonComputeParams
    {
        uint32 segmentCount{};
        uint32 renderAxis{};        // 띠의 폭 방향을 정하는 방식(EffectRibbonRenderAxis)
        float tilingDistance{};     // 텍스처가 한 번 반복되는 길이. 0이면 보이는 길이 전체에 한 번 편다
        float visibleLength{ 1.f };
        Vec4 axisFallback{};        // 폭 방향을 구하지 못했을 때 쓰는 축
        Vec4 fadeParams{};
    };

    // compute shader가 쓰는 출력이자 그릴 때의 인스턴스 정점. 셰이더 입력 레이아웃과 같아야 한다
    struct RibbonInstanceVertex
    {
        Vec4 previousPosition{};
        Vec4 currentPosition{};
        Vec4 nextPosition{};
        Vec4 nextNextPosition{};
        Vec2 lifeTime{};
        Vec4 startColor{};
        Vec4 endColor{};
        Vec4 subUVRect{};
        Vec4 segmentParams{};
        Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
    };

    struct DrawIndexedInstancedIndirectArgs
    {
        uint32 indexCountPerInstance{};
        uint32 instanceCount{};
        uint32 startIndexLocation{};
        int32 baseVertexLocation{};
        uint32 startInstanceLocation{};
    };

    static constexpr auto kRibbonShaderId{ L"Shader_EffectRibbon" };
    static constexpr auto kRibbonDistortionShaderId{ L"Shader_EffectRibbonDistortion" };
    static constexpr auto kRibbonComputeShaderId{ L"ComputeShader_RibbonStrip" };
    static constexpr auto kFallbackTexturePath{ "Effects/Textures/Shared/DefaultTexture.dds" };
    static constexpr auto kNeutralFlowTexturePath{ "Effects/Textures/Shared/DefaultFlowMap.dds" };
    // compute shader의 numthreads.x와 같아야 한다
    static constexpr uint32 kThreadCountX{ 64 };
    static constexpr uint32 kMaxCurveSubdivision{ 32 };
    static constexpr float kSmoothSampleSideWeight{ 0.25f };
    static constexpr float kParticleFollowerLaneRetireGrace{ 0.08f };
    static constexpr float kMinRenderableRibbonLength{ 0.0001f };

    ComputeSourceHistoryRibbonEmitterDesc _desc{};
    PlaybackState _playbackState{ PlaybackState::Delayed };
    bool _finishEmissionAfterHistoryUpdate{};
    float _loopElapsedTime{};
    uint32 _loopIndex{};
    vector<HistorySample> _history{};
    float _sampleIntervalAccumulator{};
    float _selfRootCollapseLength{ -1.f };
    Vec3 _selfRootSourcePosition{};
    Vec3 _selfRootPreviousSourcePosition{};
    Vec3 _selfRootHeadOffset{};
    Weak<IEffectSourcePointSampleProvider> _ribbonSourcePointSampleProvider{};
    bool _hasSelfRootPreviousSourcePosition{};
    vector<HistoryLane> _sourceLanes{};
    float _materialElapsedTime{};
    float _visibleRibbonLength{ 1.f };
    uint32 _drawSegmentCount{};
    uint32 _randomSubUVFrameIndex{};
    uint32 _sampleSerialCounter{};

    Shared<ShaderCom> _shader{};
    Shared<ComputeShaderCom> _computeShader{};
    Shared<Texture> _mainTexture{};
    Shared<Texture> _noiseTexture{};
    Shared<Texture> _maskTexture{};
    Shared<Texture> _flowTexture{};
    ComPtr<Buffer> _pointVB{};
    ComPtr<Buffer> _indexBuffer{};
    ComPtr<Buffer> _instanceBuffer{};
    ComPtr<Buffer> _computeConstantBuffer{};
    ComPtr<Buffer> _indirectArgsBuffer{};
    Shared<ComputeStructuredBuffer> _sampleInput{};
    Shared<ComputeStructuredBuffer> _computeOutput{};
    Shared<ComputeStructuredBuffer> _computeArgsOutput{};

    void Reset_PlaybackRuntime();
    void Advance_Playback(float timeDelta);
    bool Is_UpdatingHistory() const;
    bool Is_EmittingSourceSamples() const;
    void Update_History(float timeDelta);
    void Update_SelfRootHistory(float timeDelta);
    void Update_ParticleFollowerHistory(float timeDelta);
    void Insert_HistorySample(vector<HistorySample>& history, float& sampleIntervalAccumulator, const Vec3& sourcePosition);
    void Prune_History(vector<HistorySample>& history);
    void Build_RenderSamples(vector<RenderSample>& outSamples) const;
    void Build_RenderSamples(
        const vector<HistorySample>& history,
        vector<RenderSample>& outSamples,
        const Vec3* currentSourcePosition = nullptr,
        const float* visibleLengthLimit = nullptr) const;
    HRESULT Append_SegmentPayloads(
        const vector<RenderSample>& renderSamples,
        vector<SegmentPayload>& outPayloads,
        float widthMultiplier = 1.f) const;
    bool Has_RenderableHistory() const;
    bool Has_RenderableHistory(const vector<HistorySample>& history, const Vec3* currentSourcePosition = nullptr) const;
    const Vec3* Resolve_LaneCurrentHeadForRender(const HistoryLane& lane) const;
    HistoryLane* Find_HistoryLane(uint32 sourceIndex);
    void Clear_ParticleFollowerHistory();

    HRESULT Ready_Components();
    HRESULT Ready_Textures();
    HRESULT Ready_DrawBuffers();
    HRESULT Ready_ComputeBuffers();

    HRESULT Dispatch_Compute();
    HRESULT Update_ComputeInput();
    HRESULT Update_ComputeConstants();
    HRESULT Reset_IndirectArgs();
    void Copy_ComputeOutput();
    HRESULT Bind_ShaderResources();
    HRESULT Bind_MaterialResources();
    HRESULT Bind_DistortionResources();
    EffectRibbonRenderAxis Resolve_RibbonRenderAxis() const;
    Vec4 Resolve_RibbonFallbackAxis() const;
    Vec3 Resolve_SourceBasisAxis() const;
    bool Can_SubmitRender() const;
    uint32 Compute_MaxLaneRenderSegmentCount() const;
    uint32 Compute_MaxRenderSegmentCount() const;

    void Wrap_PlaybackLoop();
    float Resolve_CurrentLoopDelay() const;
    float Resolve_Duration() const;
    bool Is_DistortionFamily() const;
    RenderGroup Resolve_RenderGroup() const;
    const wchar_t* Resolve_ShaderId() const;
    uint32 Resolve_ShaderPassIndex() const;
    Vec3 Sample_HeadOffset(uint32 seed) const;
    Vec3 Resolve_HeadOffsetWorld(const Vec3& localOffset, const Quat* sourceRotation = nullptr) const;
    Vec3 Apply_HeadOffset(const Vec3& sourcePosition, const Vec3& localOffset, const Quat* sourceRotation = nullptr) const;
    bool Try_Resolve_SourcePosition(Vec3& outPosition) const;
    Vec4 Evaluate_ColorOverLife(float lifeProgress) const;
    float Evaluate_WidthScaleByLife(float lifeProgress) const;
    uint32 Evaluate_SubUVFrameIndex() const;
    void Resample_SampleLifetime();
    void Resample_RandomSubUVFrameIndex();

public:
    static Shared<ComputeSourceHistoryRibbonEmitter> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
