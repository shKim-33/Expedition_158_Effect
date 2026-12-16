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

// 번개나 광선처럼 두 점을 잇는 Beam 이미터
// 보이는 동안 매 프레임 시작점과 끝점 사이의 경로를 새로 만든다. 경로는 여러 가닥으로 흩고, 노이즈로 흔들고, 가지를 붙일 수 있다
// 경로를 띠로 펼치는 compute shader와 인스턴스 구조는 Ribbon 이미터와 같은 것을 쓴다
class ComputeGeneratedBeamEmitter final : public EffectEmitter
{
    GENERATED_GAMEOBJECT(ComputeGeneratedBeamEmitter, ObjectType::EffectEmitter);

public:
    ComputeGeneratedBeamEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context);
    ComputeGeneratedBeamEmitter(const ComputeGeneratedBeamEmitter& prototype);
    ~ComputeGeneratedBeamEmitter() override;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    HRESULT Reset_ForEffectReplay() override;
    bool Is_EffectFinished() const override;
    bool Try_Get_BlendSortWorldPosition(Vec3& outWorldPosition) const override;
    EffectSortPolicy Get_BlendSortPolicy() const override;
    int32 Get_BlendSortLayer() const override;
    float Get_BlendSortBias() const override;

private:
    enum class PlaybackState : uint8
    {
        Delayed,
        Playing,
        Completed,
    };

    struct PathSample
    {
        Vec3 position{};  // 월드 위치
        float age{};      // 이번 루프에서 Beam이 보이기 시작한 뒤 흐른 시간
        float distance{}; // 경로 시작점부터 잰 누적 길이
    };

    // 가닥 하나 또는 가지 하나의 경로
    struct PathEntry
    {
        vector<PathSample> samples{};
        uint32 stripIndex{};     // 속한 가닥의 번호. 가닥마다 다른 난수를 고르는 데 쓴다
        float widthScale{ 1.f }; // 기본 폭에 곱하는 배율. 가지는 가닥보다 가늘게 할 수 있다
    };

    // compute shader가 읽는 입력 버퍼의 원소. 경로의 구간 하나다. HLSL 쪽 구조체와 필드 순서·크기가 같아야 한다
    struct SegmentPayload
    {
        // 구간은 current~next이고, previous와 nextNext는 이음매가 꺾이지 않게 방향을 구하는 데 쓴다
        Vec4 previousPosition{};
        Vec4 currentPosition{};
        Vec4 nextPosition{};
        Vec4 nextNextPosition{};
        Vec4 currentSampleParams{}; // x: age, y: 수명, z: distance, w: widthScale
        Vec4 nextSampleParams{};
        Vec4 startColor{};
        Vec4 endColor{};
        Vec4 subUVRect{ 0.f, 0.f, 1.f, 1.f };
        Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
    };

    // compute shader가 쓰는 출력이자 그릴 때의 인스턴스 정점. 셰이더 입력 레이아웃과 같아야 한다
    struct BeamInstanceVertex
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

    // compute shader의 cbuffer. HLSL 쪽과 필드 순서·크기가 같아야 한다
    struct BeamComputeParams
    {
        uint32 segmentCount{};
        uint32 renderAxis{};        // 띠의 폭 방향을 정하는 방식(EffectRibbonRenderAxis)
        float tilingDistance{};     // 텍스처가 한 번 반복되는 길이. 0이면 보이는 길이 전체에 한 번 편다
        float visibleLength{ 1.f };
        Vec4 axisFallback{};        // 폭 방향을 구하지 못했을 때 쓰는 축
        Vec4 fadeParams{};          // Ribbon이 쓰는 값. Beam은 0으로 둔다
    };

    struct DrawIndexedInstancedIndirectArgs
    {
        uint32 indexCountPerInstance{};
        uint32 instanceCount{};
        uint32 startIndexLocation{};
        int32 baseVertexLocation{};
        uint32 startInstanceLocation{};
    };

    static constexpr auto kBeamShaderId{ L"Shader_EffectBeam" };
    static constexpr auto kBeamDistortionShaderId{ L"Shader_EffectBeamDistortion" };
    static constexpr auto kBeamComputeShaderId{ L"ComputeShader_RibbonStrip" };
    static constexpr auto kFallbackTexturePath{ "Effects/Textures/Shared/DefaultTexture.dds" };
    static constexpr auto kNeutralFlowTexturePath{ "Effects/Textures/Shared/DefaultFlowMap.dds" };
    // compute shader의 numthreads.x와 같아야 한다
    static constexpr uint32 kThreadCountX{ 64 };

    ComputeBeamEmitterDesc _desc{};

    PlaybackState _playbackState{ PlaybackState::Delayed };
    float _loopElapsedTime{};
    uint32 _loopIndex{};
    float _materialElapsedTime{};
    float _sampledVisualLife{ 1.f };
    float _visibleBeamLength{ 1.f };
    uint32 _drawSegmentCount{};
    uint32 _randomSubUVFrameIndex{};
    vector<PathEntry> _pathEntries{};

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
    void Rebuild_PathSamples();
    Vec3 Resolve_LocalEnd(uint32 stripIndex) const;
    Vec3 Transform_LocalPoint(const Vec3& localPoint) const;
    Vec3 Evaluate_NoiseOffset(uint32 stripIndex, uint32 sampleIndex, const Vec3& tangent) const;
    void Append_BranchPathEntries(const PathEntry& parentPath, uint32 stripIndex, float activeElapsedTime);
    HRESULT Append_SegmentPayloads(vector<SegmentPayload>& outPayloads);
    bool Has_RenderablePath() const;
    void Start_NextLoop();
    void Resample_VisualLife();
    float Resolve_CurrentLoopDelay() const;
    float Resolve_Duration() const;
    float Resolve_VisualLife() const;
    float Resolve_ActiveElapsedTime() const;
    bool Has_NextLoop() const;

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
    bool Can_SubmitRender() const;
    uint32 Compute_MaxRenderSegmentCount() const;
    bool Is_DistortionFamily() const;
    RenderGroup Resolve_RenderGroup() const;
    const wchar_t* Resolve_ShaderId() const;
    uint32 Resolve_ShaderPassIndex() const;
    Vec4 Evaluate_ColorOverLife(float lifeProgress) const;
    float Evaluate_WidthScaleByLife(float lifeProgress) const;
    Vec3 Evaluate_BeamEnvelopeOverLife(float lifeProgress) const;
    static PathSample Interpolate_PathSample(const PathSample& left, const PathSample& right, float targetDistance);
    uint32 Evaluate_SubUVFrameIndex(uint32 stripIndex) const;
    uint32 Resolve_RandomSubUVFrameIndex(uint32 stripIndex) const;
    uint32 Resolve_FpsSubUVFramePhaseOffset(uint32 stripIndex, uint32 rangeCount) const;
    void Resample_RandomSubUVFrameIndex();

public:
    static Shared<ComputeGeneratedBeamEmitter> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
