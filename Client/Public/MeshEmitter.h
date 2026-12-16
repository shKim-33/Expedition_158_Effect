#pragma once
#include "Client_Defines.h"
#include "EffectEmitter.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)
class ModelCom;
class ShaderCom;
class Texture;
NS_END

NS_BEGIN(Client)

// 메시를 파티클로 뿌리는 이미터
// 파티클의 스폰과 이동을 모두 CPU에서 계산하고, 살아 있는 파티클을 인스턴스 버퍼에 올려 메시를 인스턴싱으로 그린다
// 파티클 위치는 설정에 따라 이미터 기준(로컬)이나 월드 기준으로 들고 있으며, 아래에서는 이 좌표계를 시뮬레이션 공간이라 부른다
class MeshEmitter final : public EffectEmitter
{
    GENERATED_GAMEOBJECT(MeshEmitter, ObjectType::EffectEmitter);

public:
    MeshEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context);
    MeshEmitter(const MeshEmitter& prototype);
    ~MeshEmitter() override = default;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    HRESULT Reset_ForEffectReplay() override;
    bool Can_ReloadDefinition(const EffectEmitterDefinition& emitterDefinition) const override;
    HRESULT Reload_Definition(const EffectEmitterDefinition& emitterDefinition) override;
    bool Is_EffectFinished() const override;
    bool Collect_FollowerSourcePoints(vector<EffectFollowerSourcePoint>& outPoints, uint32 maxPointCount) const override;
    bool Try_Get_BlendSortWorldPosition(Vec3& outWorldPosition) const override;
    EffectSortPolicy Get_BlendSortPolicy() const override;
    int32 Get_BlendSortLayer() const override;
    float Get_BlendSortBias() const override;

protected:
    void On_EffectTransformSynced() override;

private:
    enum class PlaybackState : uint8
    {
        Delayed,
        Playing,
        Completed,
    };

    // 그릴 때의 인스턴스 정점. 셰이더 입력 레이아웃과 같아야 한다
    struct MeshInstanceVertex
    {
        Matrix world{};
        Vec4 color{ 1.f, 1.f, 1.f, 1.f };
        Vec2 lifeTime{};                             // x: 수명, y: 나이
        Vec2 padding{};                              // 16바이트 정렬을 맞추는 빈 칸
        Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
    };

    struct MeshParticleState
    {
        bool active{ false };
        float age{};
        float lifeMax{ 1.f };
        Vec3 position{};                               // 시뮬레이션 공간 위치
        Vec3 velocity{};                               // 이번 프레임에 실제로 움직인 속도. 진행 방향으로 메시를 돌릴 때 읽는다
        // 속도는 출처별로 따로 들고 있다가 수명에 따른 배율을 각각 곱해 더한다. drag도 각각에 따로 걸린다
        Vec3 initialVelocity{};
        Vec3 initialRadialVelocity{};
        Vec3 velocityCone{};
        Vec3 sourceMotionVelocity{};
        Vec3 accelerationIntegratedVelocity{};
        Vec3 acceleration{};
        float drag{};
        Vec3 baseScale{ 1.f, 1.f, 1.f };               // 수명에 따른 배율을 곱하기 전 스케일
        Vec3 spawnOffset{};                            // 스폰될 때 이미터에서 떨어져 있던 오프셋. 궤도 회전의 반지름이 된다
        Vec3 spawnPosition{};
        Quat spawnTransformRotation{ Quat::Identity }; // 스폰될 때의 이펙트 루트 회전. 월드 기준 파티클이 그때의 방향을 유지하는 데 쓴다
        Quat spawnOrientation{ Quat::Identity };       // 스폰 위치에서 바깥을 향하게 돌린 메시 회전
        bool spawnOrientationEnabled{ false };
        Vec3 rotationRadians{};
        Quat rotationQuat{ Quat::Identity };           // 각속도를 월드 기준으로 누적할 때 쓰는 회전
        Vec3 angularVelocityRadians{};
        float directionAlignRandomDelay{ 0.f };        // 진행 방향 정렬을 시작하기까지의 지연. 수명에 대한 비율이다
        float directionAlignWeightScale{ 1.f };
        Vec4 startColor{ 1.f, 1.f, 1.f, 1.f };
        Vec4 endColor{ 1.f, 1.f, 1.f, 1.f };
        Vec3 coreColorRgb{ 1.f, 0.85f, 0.45f };
    };

    // *RadialSample : 원판, 구, 원기둥 모양으로 스폰 위치를 뽑은 결과. 위치와 함께 그 자리의 방향들을 담는다
    // 방향은 스폰될 때 메시를 바깥이나 접선 쪽으로 돌리고 초기 속도의 방향을 정하는 데 쓴다. enabled가 false면 그 모양을 쓰지 않은 것이다
    struct PlaneRadialSample
    {
        bool enabled{ false };
        Vec3 localOffset{};
        Vec3 radialDirection{ 1.f, 0.f, 0.f };
        Vec3 tangentCW{ 0.f, -1.f, 0.f };
        Vec3 tangentCCW{ 0.f, 1.f, 0.f };
        Vec3 planeNormal{ 0.f, 0.f, 1.f };
        float sampleAngleRadians{};
    };

    struct SphereRadialSample
    {
        bool enabled{ false };
        Vec3 localOffset{};
        Vec3 radialDirection{ 0.f, 0.f, 1.f };
    };

    struct CylinderRadialSample
    {
        bool enabled{ false };
        Vec3 localOffset{};
        Vec3 radialDirection{ 1.f, 0.f, 0.f };
        Vec3 tangentCW{ 0.f, -1.f, 0.f };
        Vec3 tangentCCW{ 0.f, 1.f, 0.f };
        Vec3 cylinderAxis{ 0.f, 0.f, 1.f };
    };

    // 스폰하는 순간의 이미터 움직임. 파티클이 이미터의 속도를 이어받을 때 쓴다
    struct SourceMotionVelocityContext
    {
        Vec3 sourceVelocity{};
        Vec3 tangent{ 0.f, 0.f, 1.f };
        bool sourceVelocityValid{ false };
    };

    static constexpr auto kEffectMeshShaderId{ "Shader_EffectMesh" };
    static constexpr auto kEffectMeshDistortionShaderId{ "Shader_EffectMeshDistortion" };
    static constexpr auto kEffectMeshGlassShaderId{ "Shader_EffectMeshGlass" };
    static constexpr auto kFallbackTexturePath{ "Effects/Textures/Shared/DefaultTexture.dds" };

    Shared<ModelCom> _model{};
    Shared<ShaderCom> _shader{};
    wstring _loadedShaderPrototypeTag{};
    Shared<Texture> _texture{};
    Shared<Texture> _noiseTexture{};
    Shared<Texture> _maskTexture{};
    Shared<Texture> _flowTexture{};
    ComPtr<Buffer> _instanceBuffer{};

    MeshEmitterDesc _desc{};
    int _opacitySourceIndex{};
    bool _isReady{ false };
    mutable bool _sphereRadialMeshOrientationFallbackLogged{ false };
    mutable bool _planeRadialMeshOrientationFallbackLogged{ false };
    mutable bool _cylinderRadialMeshOrientationFallbackLogged{ false };
    mutable bool _meshDirectionAlignFallbackLogged{ false };

    vector<MeshParticleState> _particles{};
    vector<MeshInstanceVertex> _instancePayload{};
    uint32 _activeInstanceCount{};
    uint32 _nextSpawnCursor{};
    uint32 _instanceCapacity{};
    Vec3 _sourceMotionVelocity{};
    Vec3 _sourceMotionTangent{ 0.f, 0.f, 1.f };
    Vec3 _lastSourceMotionCenter{};
    bool _sourceMotionVelocityValid{ false };
    bool _hasLastSourceMotionCenter{ false };

    vector<bool> _burstExecuted{};
    float _emitterElapsedTime{};
    float _spawnAccumulator{};
    float _sampledSpawnRate{ 10.f };
    float _sampledSpawnRateScale{ 1.f };

    PlaybackState _playbackState{ PlaybackState::Delayed };
    float _loopElapsedTime{};
    uint32 _loopIndex{};
    bool _completedKillDispatched{};

    bool Is_CompatibleReloadDesc(const MeshEmitterDesc& desc) const;
    bool Has_MaterialOverride(const MeshEmitterDesc& desc) const;
    HRESULT Apply_DescForReload(const MeshEmitterDesc& desc);

    HRESULT Ready_Components();
    HRESULT Ready_Shader();
    HRESULT Ready_InstanceBuffer();
    HRESULT Ready_EffectMaterialTextures();
    HRESULT Ready_OptionalTexture(const string& textureGuid, const string& texturePath, Shared<Texture>& outTexture);
    wstring Resolve_ModelPath() const;

    HRESULT Bind_EffectMaterialResources();
    HRESULT Bind_ModelMaterialResourcesForMesh(uint32 meshIndex, uint32 materialIndex);
    HRESULT Bind_DistortionResources();
    bool Is_DistortionFamily() const;
    bool Is_MeshGlassFamily() const;
    Matrix Build_InstanceMatrix(const MeshParticleState& particle) const;
    Vec3 Resolve_ParticleWorldPosition(const MeshParticleState& particle) const;
    RenderGroup Resolve_RenderGroup() const;
    uint32 Resolve_ShaderPassIndex() const;

    void Reset_PlaybackRuntime();
    void Advance_Playback(float timeDelta);
    void Kill_ParticlesOnCompleted();
    void Start_NextLoop();
    float Resolve_CurrentLoopDelay() const;
    float Resolve_Duration() const;
    bool Has_NextLoop() const;
    bool Can_SubmitRender() const;

    uint32 Count_ActiveParticles() const;
    uint32 Consume_SpawnRequest(float timeDelta);
    void Resample_LoopSpawnDistributions();
    float Sample_SpawnDistribution(const Vec2& range, const PointParticleRandomSeedRuntimeDesc& seed, uint32 salt) const;
    void Spawn_Particles(uint32 spawnRequest);
    void Activate_Particle(MeshParticleState& particle, uint32 seed, uint32 particleIndex, uint32 placementIndex, uint32 placementCount);
    void Update_Particles(float timeDelta);
    void Update_InstanceBuffer();

    Vec3 Sample_InitialOffset(
        uint32 seed,
        uint32 particleIndex,
        uint32 placementIndex,
        uint32 placementCount,
        PlaneRadialSample& outPlaneRadialSample,
        SphereRadialSample& outSphereRadialSample,
        CylinderRadialSample& outCylinderRadialSample) const;
    Quat Build_SphereRadialMeshOrientation(const SphereRadialSample& sample, bool& outEnabled) const;
    Quat Build_PlaneRadialMeshOrientation(const PlaneRadialSample& sample, bool& outEnabled) const;
    Quat Build_CylinderMeshOrientation(const CylinderRadialSample& sample, bool& outEnabled) const;
    float Evaluate_DirectionAlignWeight(float lifeProgress, const MeshParticleState& particle) const;
    Quat Build_MeshDirectionAlignTargetOrientation(const Vec3& visualPosition, bool& outEnabled) const;
    void Sample_InitialVelocityChannels(
        MeshParticleState& particle,
        const Vec3& spawnPosition,
        const PlaneRadialSample& planeRadialSample,
        const SourceMotionVelocityContext& sourceMotionContext,
        uint32 seed) const;
    void Update_SourceMotionVelocity(float timeDelta);
    Vec3 Evaluate_OrbitOffset(const MeshParticleState& particle, float lifeProgress) const;
    Vec3 Sample_Acceleration(uint32 seed) const;
    float Sample_Drag(uint32 seed) const;
    Vec4 Sample_Color(
        const Vec4& minColor,
        const Vec4& maxColor,
        const PointParticleRandomSeedRuntimeDesc& colorSeed,
        const PointParticleRandomSeedRuntimeDesc& alphaSeed,
        uint32 seed) const;
    Vec3 Sample_InitialScale(uint32 seed) const;
    Vec3 Sample_InitialRotation(uint32 seed) const;
    Vec3 Sample_InitialAngularVelocity(uint32 seed) const;
    float Evaluate_VelocityScaleByLifeChannel(const PointParticleFloatCurveRuntimeDesc& curve, float lifeProgress) const;
    Vec3 Evaluate_ScaledVelocityChannels(const MeshParticleState& particle, float lifeProgress) const;
    Vec3 Evaluate_AccelerationByLife(const MeshParticleState& particle, float lifeProgress) const;
    Vec3 Evaluate_ScaleByLife(float lifeProgress) const;
    Vec3 Evaluate_RotationByLife(float lifeProgress) const;
    Vec3 Evaluate_AngularVelocityScaleByLife(float lifeProgress) const;
    Vec4 Evaluate_ColorOverLife(const MeshParticleState& particle, float lifeProgress) const;
    Vec3 Evaluate_MeshVector3Curve(const MeshVector3CurveRuntimeDesc& desc, float lifeProgress, const Vec3& fallbackValue) const;
    Vec3 Resolve_LocalVector(const Vec3& localVector) const;
    Vec3 Resolve_WorldVectorToSimulation(const Vec3& worldVector) const;
    Vec3 Resolve_LocalPoint(const Vec3& localPoint) const;
    Vec3 Resolve_WorldPointToSimulation(const Vec3& worldPoint) const;
    float RandomRange(float minValue, float maxValue, uint32 seed) const;

public:
    static Shared<MeshEmitter> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
