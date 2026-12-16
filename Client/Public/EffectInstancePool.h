#pragma once

#include "Base.h"
#include "Client_Defines.h"
#include "EffectRuntime_Types.h"
#include <unordered_map>

NS_BEGIN(Engine)
class GameObject;
class EffectInstance;
NS_END

NS_BEGIN(Client)

// 이펙트 인스턴스를 이펙트별 고정 용량 풀로 관리하는 클래스
// 만드는 비용이 큰 인스턴스를 로딩 때 Reserve()로 미리 만들어 두고, 재생할 때는 대기 중인 것을 빌려주기만 한다
class EffectInstancePool final : public Base
{
public:
    // Acquire()에 넘기는 요청. 어떤 이펙트를, 어디에, 어떤 상태로 재생할지
    struct AcquireDesc
    {
        wstring effectName{};
        Shared<const EffectDefinition> definition{}; // 비워 두면 effectName으로 불러온다

        // 이펙트를 올릴 레벨과 레이어
        uint32 layerLevelIndex{ ETOI(LevelType::Static) };
        wstring layerTag{};

        Vec3 worldPosition{ Vec3::Zero };
        Vec3 scale{ Vec3::One };
        Quat worldRotation{ Quat::Identity };
        float playbackSpeed{ 1.f };

        // Trail, Ribbon 이미터가 따라갈 위치를 알려 주는 쪽
        Weak<IEffectTrailSampleProvider> trailSampleProvider{};
        EffectHistorySourceGroupKey trailSampleGroupKey{};
        Weak<IEffectSourcePointSampleProvider> sourcePointSampleProvider{};
        EffectHistorySourceGroupKey sourcePointGroupKey{};
        Weak<IEffectSourcePointSampleProvider> ribbonSourcePointSampleProvider{};

        // true면 재생이 끝났을 때 풀이 거둬 가고, false면 빌려 간 쪽이 Release()를 불러야 한다
        bool autoReleaseOnFinished{ true };
    };

    // Acquire()가 돌려주는 값. 반환할 때 Release()에 그대로 넘긴다
    struct EffectHandle
    {
        Shared<GameObject> effectObject{};
        wstring effectName{};
        bool requiresManualRelease{ false }; // Trail, Ribbon 이미터가 있으면 true. 빌려 간 쪽이 정한 시점에 반환한다

        // 풀 안에서의 자리. 풀만 읽는다
        uint32 bucketIndex{};
        uint32 slotIndex{};
        uint32 serial{}; // 빌려줄 때마다 새로 매기는 번호. 이미 반환했거나 사라진 자리의 핸들을 걸러 낸다
    };

    struct ReserveResult
    {
        uint32 existingCount{}; // 이미 만들어져 있던 개수
        uint32 createdCount{};  // 이번 호출에서 새로 만든 개수
    };

    // 디버그 창 및 로그에 띄우는 수치
    struct DebugSummary
    {
        uint32 totalCount{};
        uint32 inUseCount{};
        uint32 idleCount{};
        uint32 growCount{}; // 용량이 모자라 재생 도중에 새로 만든 횟수. 0이 목표다
    };

public:
    EffectInstancePool() = default;
    ~EffectInstancePool() override = default;

public:
    HRESULT Acquire(const AcquireDesc& desc, EffectHandle& outHandle);
    void Release(const EffectHandle& handle);
    void Release_Finished();
    void Clear();

    HRESULT Reserve(const AcquireDesc& desc, uint32 capacity, uint32 maxCreateCount, ReserveResult* outResult = nullptr);

public: // 에디터, 디버그용
    HRESULT Reload_Definition(const AcquireDesc& desc, EffectHandle& handle);
    void Discard_Idle(const wstring& effectName);
    uint32 Discard_AllIdle();

    DebugSummary Get_DebugSummary() const;
    string Build_DebugActiveEffectBreakdown(uint32 maxItems = 8) const;

private:
    static constexpr uint32 kNoSlot{ UINT32_MAX };

    // 인스턴스 하나가 들어가는 자리. instance가 비어 있으면 아직 만들지 않았거나 지워진 자리다
    struct PoolSlot
    {
        Shared<EffectInstance> instance{};
        Shared<const EffectDefinition> definition{};

        uint32 serial{};            // 빌려준 동안에만 0이 아니다
        uint32 nextFree{ kNoSlot }; // 대기 중일 때, 다음 대기 자리의 번호
        bool inUse{ false };
        bool autoReleaseOnFinished{ true };
    };

    // 같은 이펙트의 인스턴스만 모은 풀. 구성이 같으므로 어느 대기 자리든 바로 빌려줄 수 있다
    struct Bucket
    {
        wstring effectName{};
        uint32 layerLevelIndex{};
        wstring layerTag{};
        Shared<const EffectDefinition> definition{}; // 처음 빌릴 때 한 번 읽어 둔 정의

        vector<PoolSlot> slots{};
        uint32 firstFree{ kNoSlot }; // 대기 자리 목록의 맨 앞
        uint32 inUseCount{};
    };

    vector<Bucket> _buckets{};
    unordered_map<wstring, uint32> _bucketIndexByKey{};
    uint32 _nextSerial{};
    uint32 _growCount{};

private:
    Shared<const EffectDefinition> Resolve_Definition(const AcquireDesc& desc, Bucket& bucket);

    uint32 Find_OrAdd_Bucket(const AcquireDesc& desc);

    HRESULT Create_Instance(Bucket& bucket, const AcquireDesc& desc, const Shared<const EffectDefinition>& definition);
    HRESULT Spawn_NewInstance(
        const AcquireDesc& desc,
        const Shared<const EffectDefinition>& definition,
        Shared<EffectInstance>& outInstance);

    HRESULT Play_Instance(
        const AcquireDesc& desc,
        const Shared<const EffectDefinition>& definition,
        const Shared<EffectInstance>& instance);
    void Fill_Handle(
        const AcquireDesc& desc,
        const Shared<const EffectDefinition>& definition,
        const Shared<EffectInstance>& instance,
        EffectHandle& outHandle) const;

    void Push_Free(Bucket& bucket, uint32 slotIndex);
    uint32 Pop_Free(Bucket& bucket);
    void Rebuild_FreeList(Bucket& bucket);

    PoolSlot* Find_InUseSlot(const EffectHandle& handle);

    void Return_Slot(Bucket& bucket, uint32 slotIndex);
    void Destroy_Instance(PoolSlot& slot, uint32 layerLevelIndex);
    uint32 Discard_IdleSlots(Bucket& bucket);
    void Clear_DestroyedSlots(Bucket& bucket);

public:
    static Unique<EffectInstancePool> Create();
    void Free() override;
};

NS_END
