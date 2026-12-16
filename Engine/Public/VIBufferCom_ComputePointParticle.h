#pragma once
#include "EffectRuntime_Types.h"
#include "Particle_Types.h"
#include "VIBufferCom_Instance.h"

NS_BEGIN(Engine)

class ComputeShaderCom;
class ComputeStructuredBuffer;

// 파티클의 스폰·수명·이동을 compute shader로 계산하고, 그 결과를 인스턴스 버퍼로 복사해 점 하나를 파티클 수만큼 그린다
// 그릴 개수도 compute shader가 indirect draw 인자 버퍼에 써 주므로 CPU는 GPU 결과를 읽어 오지 않는다
class ENGINE_DLL VIBufferCom_ComputePointParticle final : public VIBufferCom_Instance
{
    GENERATED_COMPONENT(VIBufferCom_ComputePointParticle);

public:
    VIBufferCom_ComputePointParticle(const ComPtr<Device>& device, const ComPtr<Context>& context);
    VIBufferCom_ComputePointParticle(const VIBufferCom_ComputePointParticle& prototype);
    ~VIBufferCom_ComputePointParticle() override;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    HRESULT Render() override;

    void Dispatch_Compute(
        float timeDelta,
        uint32 spawnRequest,
        uint32 spawnSerialBase,
        float lifetimeSamplePhase,
        float emitterElapsedTime,
        bool killActiveParticles);
    void Update_RuntimeDesc(const ComputePointParticleDesc& desc);
    void Set_Center(const Vec3& center);
    void Set_EmitterBasis(const Vec3& right, const Vec3& up, const Vec3& look);
    HRESULT Reset_ForEffectReplay();
    bool Has_ActiveParticles() const { return _hasActiveParticles; }
    bool Collect_FollowerSourcePoints(vector<EffectFollowerSourcePoint>& outPoints, uint32 maxPointCount) const;

private:
    // indirect draw 인자. DrawInstancedIndirect와 DrawIndexedInstancedIndirect가 같은 버퍼를 서로 다른 뜻으로 읽어서
    // 뜻이 갈리는 칸은 value*로 둔다. instanceCount는 compute shader가 채운다
    struct ComputeIndirectArgs
    {
        uint32 value0{};
        uint32 instanceCount{};
        uint32 value2{};
        int32 value3{};
        uint32 startInstanceLocation{};
    };

    // 파티클 하나의 수명 상태. compute shader만 읽고 쓰며 프레임이 바뀌어도 유지된다
    // HLSL 쪽 구조체와 필드 순서·크기가 같아야 한다
    struct ParticleLifecycleState
    {
        float lifeAge{};
        float lifeMax{};
        uint32 particleSeed{};
        uint32 active{};
        uint32 placementIndex{};
        uint32 placementCount{};
        uint32 reserved0{};
        uint32 reserved1{};
    };

    // compute shader의 numthreads.x와 같아야 한다
    static constexpr uint32 kThreadCountX{ 64 };

    ComputePointParticleDesc _desc{};

    Shared<ComputeShaderCom> _computeShader{};
    Shared<ComputeStructuredBuffer> _computeOutput{};
    Shared<ComputeStructuredBuffer> _computeArgsOutput{};
    Shared<ComputeStructuredBuffer> _lifecycleState{};
    vector<ParticleLifecycleState> _initialLifecycleState{};
    vector<ParticleInstanceVertex> _emptyInstancePayload{};
    float _elapsedTime{};
    float _deltaTime{};
    float _lifetimeSamplePhase{};
    uint32 _spawnRequest{};
    uint32 _spawnSerialBase{};
    uint32 _killActiveParticles{};
    Vec3 _sourceMotionVelocity{};
    Vec3 _previousSourceMotionCenter{};
    bool _hasPreviousSourceMotionCenter{ false };
    bool _sourceMotionVelocityValid{ false };
    bool _hasActiveParticles{ false };

    ComPtr<Buffer> _computeConstantBuffer{};
    ComPtr<Buffer> _indirectArgsBuffer{};

    HRESULT Ready_VertexBuffer();
    HRESULT Ready_ComputeShader();
    HRESULT Ready_ComputeOutput();
    HRESULT Ready_LifecycleState();
    HRESULT Ready_InstanceBuffer();
    HRESULT Ready_IndexedDrawBuffer();
    HRESULT Ready_IndirectArgsBuffers();
    HRESULT Ready_ConstantBuffer();

    HRESULT Run_Compute();
    HRESULT Update_ConstantBuffer();
    HRESULT Reset_IndirectArgs();
    HRESULT Copy_OutputToInstanceVB();
    HRESULT Copy_OutputToIndirectArgs();
    HRESULT Ready_ResetBaseline();
    ParticleLifecycleState Make_InitialLifecycleState(uint32 index) const;

public:
    static Shared<VIBufferCom_ComputePointParticle> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<Component> Clone(void* arg) override;
    void Free() override;
};

NS_END
