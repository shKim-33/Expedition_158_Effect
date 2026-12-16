#pragma once
#include "GameObject.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)

// 이펙트를 이루는 이미터의 공통 부모. EffectInstance가 자식으로 만들어 매 프레임 갱신한다
// 파티클을 계산하고 그리는 일은 파생 클래스가 한다
// 만든 직후 Attach_ToEffect를 한 번 받는다. 풀에서 꺼내 다시 재생할 때는 새로 만들지 않고 Reset_ForEffectReplay와 Bind_*를 다시 받는다
class ENGINE_DLL EffectEmitter abstract : public GameObject
{
public:
    // EffectInstance가 이미터를 만든 직후 Attach_ToEffect로 넘기는 값
    struct AttachDesc
    {
        Shared<GameObject> effectOwner{};           // 이미터가 속한 EffectInstance
        uint32 emitterId{};
        string emitterName{};
        Vec3 localPosition{ 0.f, 0.f, 0.f };        // effectOwner 기준 위치
        Vec3 localRotationDegrees{ 0.f, 0.f, 0.f }; // effectOwner 기준 회전. 오일러 각(도)
        bool useLocalSpace{ false };                // true면 파티클이 effectOwner를 따라 움직인다. MeshEmitter만 읽는다
        uint32 effectPlaybackSeed{ 0 };             // 이펙트를 재생할 때마다 바뀌는 난수 seed
    };

public:
    EffectEmitter(const ComPtr<Device>& device, const ComPtr<Context>& context);
    EffectEmitter(const EffectEmitter& prototype);
    ~EffectEmitter() override = default;

public:
    HRESULT Attach_ToEffect(const AttachDesc& runtimeDesc);
    void Sync_FromEffectOwner();
    void Set_EffectPlaybackSeed(uint32 effectPlaybackSeed);
    void Set_RuntimeLocalTransform(const Vec3& localPosition, const Vec3& localRotationDegrees);

public:
    virtual HRESULT Reset_ForEffectReplay();
    virtual bool Can_ReloadDefinition(const EffectEmitterDefinition& emitterDefinition) const;
    virtual HRESULT Reload_Definition(const EffectEmitterDefinition& emitterDefinition);
    virtual bool Is_EffectFinished() const;

public:
    virtual void Bind_TrailSampleProvider(const Weak<IEffectTrailSampleProvider>& provider);
    virtual void Bind_SourcePointSampleProvider(const Weak<IEffectSourcePointSampleProvider>& provider);
    virtual void Bind_RibbonSourcePointSampleProvider(const Weak<IEffectSourcePointSampleProvider>& provider);
    virtual bool Collect_FollowerSourcePoints(vector<EffectFollowerSourcePoint>& outPoints, uint32 maxPointCount) const;

public:
    virtual void Set_MaterialRevealOverride(float alphaMultiplier, float alphaErosion);
    virtual void Set_MaterialTintOverride(const Vec4& targetTint, float strength);

public:
    virtual bool Try_Get_BlendSortWorldPosition(Vec3& outWorldPosition) const;
    virtual EffectSortPolicy Get_BlendSortPolicy() const;
    virtual int32 Get_BlendSortLayer() const;
    virtual float Get_BlendSortBias() const;

public:
    uint32 Get_EmitterId() const { return _emitterId; }

protected:
    Weak<GameObject> _effectOwner{};
    uint32 _emitterId{};
    string _emitterName{};
    Vec3 _localPosition{ 0.f, 0.f, 0.f };
    Vec3 _localRotationDegrees{ 0.f, 0.f, 0.f };
    bool _useLocalSpace{ false };
    uint32 _effectPlaybackSeed{ 0 };

protected:
    virtual void On_EffectTransformSynced() {}

public:
    Shared<GameObject> Clone(void* arg) override = 0;
};

NS_END
