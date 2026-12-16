#pragma once
#include "Client_Defines.h"
#include "EffectEmitter.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)
class ShaderCom;
class Texture;
NS_END

NS_BEGIN(Client)

// 움직이는 점이 지나간 길 위에 스프라이트를 도장 찍듯 남기는 이미터
// 따라갈 점은 Ribbon 이미터와 같다. 이펙트를 붙인 쪽이 알려 주는 한 점(없으면 이미터 위치)이거나 다른 이미터의 파티클들이다
// 찍힌 스프라이트 하나를 스탬프라 부른다. 스탬프는 저마다 수명과 속도를 갖고, 설정에 따라 지나온 길을 따라 움직인다
// 스탬프의 생성과 이동은 모두 CPU에서 계산하고, 그릴 때 인스턴스 버퍼에 올린다
class ComputeSourceHistorySpriteTrailEmitter final : public EffectEmitter
{
    GENERATED_GAMEOBJECT(ComputeSourceHistorySpriteTrailEmitter, ObjectType::EffectEmitter);

public:
    ComputeSourceHistorySpriteTrailEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context);
    ComputeSourceHistorySpriteTrailEmitter(const ComputeSourceHistorySpriteTrailEmitter& prototype);
    ~ComputeSourceHistorySpriteTrailEmitter() override;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    HRESULT Reset_ForEffectReplay() override;
    bool Is_EffectFinished() const override;
    void Bind_SourcePointSampleProvider(const Weak<IEffectSourcePointSampleProvider>& provider) override;
    bool Try_Get_BlendSortWorldPosition(Vec3& outWorldPosition) const override;
    EffectSortPolicy Get_BlendSortPolicy() const override;
    int32 Get_BlendSortLayer() const override;
    float Get_BlendSortBias() const override;

private:
    enum class PlaybackState : uint8
    {
        Delayed,
        Emitting,  // 점을 따라가며 길을 기록하고 스탬프를 찍는다
        Draining,  // 스탬프는 더 찍지 않고, 남은 스탬프가 수명이 다해 사라지기를 기다린다
        Completed,
    };

    // 점이 지나간 길 위의 한 점
    struct HistorySample
    {
        Vec3 position{};
        float age{};
        float distanceFromHead{}; // 가장 최근 점부터 잰 누적 길이
        float recordedSpeed{};    // 이 점을 지날 때의 점의 속력. 스탬프가 길을 되짚을 때 같은 빠르기를 낸다
    };

    struct Stamp
    {
        Vec3 center{};
        Vec3 tangent{ 1.f, 0.f, 0.f }; // 찍힌 곳에서 길이 뻗은 방향. 스프라이트의 길이 방향이 된다
        float age{};
        float lifetime{ 0.18f };
        uint32 serial{};               // 찍힌 순번. 스탬프마다 다른 난수를 고르는 데 쓴다
        uint32 frameIndex{};
        Vec4 startColor{ 1.f, 1.f, 1.f, 1.f };
        Vec4 endColor{ 1.f, 1.f, 1.f, 1.f };
        Vec3 coreColorRgb{ 1.f, 0.85f, 0.45f };
        float widthScale{ 1.f };
        float lengthScale{ 1.f };
        float initialRotationRadians{};
        float initialAngularVelocityRadians{};
        Vec2 initialTiltDegrees{};
        Vec2 tiltOverLifeDegrees{};
        // 속도는 출처별로 따로 들고 있다가 수명에 따른 배율을 각각 곱해 더한다
        Vec3 velocity{};
        Vec3 initialVelocity{};
        Vec3 initialRadialVelocity{};
        Vec3 velocityCone{};
        Vec3 sourceMotionVelocity{};
        Vec3 accelerationIntegratedVelocity{};
        Vec3 acceleration{};
        float drag{};
        // pathFollow* : 찍힌 뒤 길을 따라 머리나 꼬리 쪽으로 움직인다
        bool pathFollowActive{};
        bool pathFollowArrived{};
        float pathDistanceFromHead{};
        float pathFollowSpeed{ 1.f };
        float pathFollowStartDelay{};
        // pathReplay* : 잠시 머문 뒤 점이 지나간 길을 되짚어 간다
        bool pathReplayActive{};
        bool pathReplayArrived{};
        float pathReplayDelayRemaining{};
        float pathReplayStartDistance{};
        float pathReplayElapsedTime{};
    };

    // 스탬프를 찍는 순간의 점의 움직임. 스탬프가 점의 속도를 이어받을 때 쓴다
    struct SourceMotionVelocityContext
    {
        Vec3 sourceVelocity{};
        Vec3 tangent{ 1.f, 0.f, 0.f };
        bool sourceVelocityValid{};
    };

    // 다른 이미터의 파티클 하나를 따라가는 길과 거기에 찍힌 스탬프
    struct HistoryLane
    {
        uint32 sourceIndex{};            // 따라가는 파티클의 번호
        Vec3 lastValidTangent{ 1.f, 0.f, 0.f };
        vector<HistorySample> history{}; // 맨 앞이 가장 최근 점이다
        vector<Stamp> stamps{};          // 맨 앞이 가장 최근 스탬프다
        float sampleAccumulator{};
        float stampDistanceAccumulator{}; // 마지막 스탬프를 찍은 뒤 점이 움직인 거리
        float stampTimeAccumulator{};     // 마지막 스탬프를 찍은 뒤 흐른 시간
        float missingTime{};              // 파티클을 마지막으로 본 뒤 흐른 시간
        bool activeThisFrame{};
    };

    // 루프가 바뀔 때 지난 루프의 길과 스탬프를 넘겨받아, 스탬프가 다 사라질 때까지 들고 있는다
    struct RetiredLoopStroke
    {
        vector<HistorySample> history{};
        vector<Stamp> stamps{};
        Vec3 lastValidTangent{ 1.f, 0.f, 0.f };
    };

    // 그릴 때의 인스턴스 정점. 셰이더 입력 레이아웃과 같아야 한다
    struct StampInstanceVertex
    {
        Vec4 centerAndLength{};
        Vec4 tangentAndWidth{};
        Vec2 lifeTime{};
        Vec4 startColor{};
        Vec4 endColor{};
        Vec4 subUVRect{ 0.f, 0.f, 1.f, 1.f };
        Vec4 rotationAndTilt{};
        Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
    };

    static constexpr auto kShaderId{ L"Shader_EffectSourceHistorySpriteTrail" };
    static constexpr auto kFallbackTexturePath{ "Effects/Textures/Shared/DefaultTexture.dds" };
    static constexpr uint32 kPointVertexCount{ 1 };
    static constexpr uint32 kMaxCurveSubdivision{ 32 };
    static constexpr uint32 kMaxRetiredLoopStrokeCount{ 4 };
    static constexpr float kParticleFollowerLaneRetireGrace{ 0.08f };

    ComputeSourceHistorySpriteTrailEmitterDesc _desc{};
    PlaybackState _playbackState{ PlaybackState::Delayed };
    bool _finishEmissionAfterUpdate{};
    float _loopElapsedTime{};
    uint32 _loopIndex{};
    float _materialElapsedTime{};
    Vec3 _selfRootLastValidTangent{ 1.f, 0.f, 0.f };
    vector<HistorySample> _history{};
    vector<Stamp> _stamps{};
    float _sampleAccumulator{};
    float _stampDistanceAccumulator{};
    float _stampTimeAccumulator{};
    vector<HistoryLane> _sourceLanes{};
    vector<RetiredLoopStroke> _retiredLoopStrokes{};
    uint32 _drawStampCount{};
    uint32 _stampSerialCounter{};
    int _opacitySourceIndex{};

    Shared<ShaderCom> _shader{};
    Shared<Texture> _mainTexture{};
    Shared<Texture> _noiseTexture{};
    Shared<Texture> _maskTexture{};
    ComPtr<Buffer> _pointVB{};
    ComPtr<Buffer> _instanceBuffer{};

    void Reset_PlaybackRuntime();
    void Reset_LoopScopedRuntime();
    void Advance_Playback(float timeDelta);
    bool Is_EmittingSourceSamples() const;
    void Update_HistoryAndStamps(float timeDelta);
    void Update_SelfRoot(float timeDelta);
    void Update_ParticleFollowers(float timeDelta);
    void Update_Lane(HistoryLane& lane, const Vec3& sourcePosition, float timeDelta);
    void Retire_ActiveLoopStrokes();
    void Update_RetiredLoopStrokes(float timeDelta);
    bool Has_LiveStamps() const;
    void Age_Stamps(vector<Stamp>& stamps, float timeDelta) const;
    void Update_StampMotion(Stamp& stamp, float timeDelta) const;
    void Insert_HistorySample(vector<HistorySample>& history, float& sampleAccumulator, const Vec3& sourcePosition);
    void Update_PathFollowStamps(vector<Stamp>& stamps, const vector<HistorySample>& history, const Vec3& fallbackTangent, float timeDelta) const;
    void Update_PathReplayStamps(vector<Stamp>& stamps, const vector<HistorySample>& history, const Vec3& fallbackTangent, float timeDelta) const;
    void Prune_History(vector<HistorySample>& history, float requiredTailDistance = 0.f) const;
    void Recompute_Distances(vector<HistorySample>& history) const;
    bool Try_ResolveSmoothedHistoryTangent(const vector<HistorySample>& history, size_t sampleIndex, Vec3& outTangent) const;
    float Resolve_RequiredHistoryDistance(const vector<Stamp>& stamps) const;
    float Resolve_HistoryDistanceForPosition(const vector<HistorySample>& history, const Vec3& position) const;
    bool Sample_HistoryAtDistance(
        const vector<HistorySample>& history,
        float distanceFromHead,
        const Vec3& fallbackTangent,
        Vec3& outPosition,
        Vec3& outTangent) const;
    float Sample_RecordedSpeedAtDistance(const vector<HistorySample>& history, float distanceFromHead) const;
    void Spawn_StampsForPath(
        vector<Stamp>& stamps,
        float& distanceAccumulator,
        float& timeAccumulator,
        Vec3& lastValidTangent,
        const vector<HistorySample>& history,
        const Vec3& previousPosition,
        const Vec3& currentPosition,
        float timeDelta);
    void Push_Stamp(
        vector<Stamp>& stamps,
        const Vec3& center,
        const Vec3& tangent,
        const SourceMotionVelocityContext& sourceMotionContext,
        float pathDistanceFromHead);
    HistoryLane* Find_HistoryLane(uint32 sourceIndex);

    HRESULT Ready_Components();
    HRESULT Ready_Texture();
    HRESULT Ready_OptionalTexture(Shared<Texture>& outTexture, const string& textureGuid, const string& texturePath);
    HRESULT Ready_DrawBuffers();

    HRESULT Update_InstanceBuffer();
    HRESULT Append_StampInstances(const vector<Stamp>& stamps, vector<StampInstanceVertex>& outInstances) const;
    HRESULT Bind_ShaderResources();
    bool Can_SubmitRender() const;
    uint32 Compute_MaxStampCount() const;

    float Resolve_CurrentLoopDelay() const;
    float Resolve_Duration() const;
    bool Has_NextLoop() const;
    void Start_NextLoop();
    RenderGroup Resolve_RenderGroup() const;
    uint32 Resolve_ShaderPassIndex() const;
    bool Try_Resolve_SourcePosition(Vec3& outPosition) const;
    float Sample_Lifetime(uint32 stampSerial) const;
    Vec2 Sample_InitialSize(uint32 stampSerial) const;
    float Sample_InitialRotation(uint32 stampSerial) const;
    float Sample_InitialAngularVelocity(uint32 stampSerial) const;
    Vec2 Sample_InitialTilt(uint32 stampSerial) const;
    Vec2 Sample_TiltOverLife(uint32 stampSerial) const;
    void Sample_InitialVelocityChannels(
        Stamp& stamp,
        uint32 stampSerial,
        const Vec3& spawnCenter,
        const SourceMotionVelocityContext& sourceMotionContext) const;
    Vec3 Sample_Acceleration(uint32 stampSerial) const;
    float Sample_Drag(uint32 stampSerial) const;
    float Sample_PathFollowSpeed(uint32 stampSerial) const;
    float Sample_PathFollowStartDelay(uint32 stampSerial) const;
    Vec4 Sample_Color(const Vec4& minColor, const Vec4& maxColor, const PointParticleRandomSeedRuntimeDesc& seed, uint32 stampSerial, uint32 salt) const;
    float Sample_Range(float minValue, float maxValue, const PointParticleRandomSeedRuntimeDesc& seed, uint32 stampSerial, uint32 salt) const;
    Vec2 Sample_Vector2Range(const Vec2& minValue, const Vec2& maxValue, const PointParticleRandomSeedRuntimeDesc& seed, uint32 stampSerial, uint32 salt) const;
    Vec3 Sample_VectorRange(const Vec3& minValue, const Vec3& maxValue, const PointParticleRandomSeedRuntimeDesc& seed, uint32 stampSerial, uint32 salt) const;
    Vec4 Evaluate_ColorOverLife(const Stamp& stamp, float lifeProgress) const;
    float Evaluate_WidthScaleByLife(float lifeProgress) const;
    float Evaluate_LengthScaleByLife(float lifeProgress) const;
    float Evaluate_RotationOverLife(float lifeProgress) const;
    float Evaluate_RotationRateScaleByLife(float lifeProgress) const;
    Vec2 Evaluate_SpriteTiltOverLife(const Stamp& stamp, float lifeProgress) const;
    float Evaluate_VelocityScaleByLifeChannel(const PointParticleFloatCurveRuntimeDesc& curve, float lifeProgress) const;
    Vec3 Evaluate_ScaledVelocityChannels(const Stamp& stamp, float lifeProgress) const;
    Vec3 Evaluate_AccelerationByLife(const Stamp& stamp, float lifeProgress) const;
    float Evaluate_PathReplayDrainCurve(float progress) const;
    uint32 Evaluate_SubUVFrameIndex(const Stamp& stamp) const;
    uint32 Sample_RandomSubUVFrameIndex(uint32 stampSerial, uint32 startFrame, uint32 frameCount, uint32 rangeCount) const;

public:
    static Shared<ComputeSourceHistorySpriteTrailEmitter> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
