#include "EffectInstancePool.h"

#include "EffectAssetRuntimeLoader.h"
#include "EffectInstance.h"
#include "GameInstance.h"
#include "Helper_String.h"
#include <algorithm>

NS_BEGIN(Client)

namespace
{
    wstring Make_EffectInstanceDisplayName(
        const EffectInstancePool::AcquireDesc& desc,
        const Shared<const EffectDefinition>& definition)
    {
        if (definition && !definition->name.empty())
            return String::ToWString(definition->name);

        wstring displayName = desc.effectName;
        const size_t slashPos = displayName.find_last_of(L"\\/");
        if (slashPos != wstring::npos)
            displayName = displayName.substr(slashPos + 1);

        constexpr wstring_view effectSuffix = L".effect.json";
        if (displayName.ends_with(effectSuffix))
            displayName.erase(displayName.size() - effectSuffix.size());
        else if (constexpr wstring_view shortEffectSuffix = L".effect"; displayName.ends_with(shortEffectSuffix))
            displayName.erase(displayName.size() - shortEffectSuffix.size());

        return displayName.empty() ? L"EffectInstance" : displayName;
    }

    // 같은 이펙트가 "이름"과 "이름.effect.json" 두 형태로 요청된다. 풀은 확장자를 뗀 이름으로 묶는다
    wstring Normalize_EffectName(const wstring& effectName)
    {
        constexpr wstring_view kExtension = L".effect.json";
        if (!effectName.ends_with(kExtension))
            return effectName;

        return effectName.substr(0, effectName.size() - kExtension.size());
    }

    // 이름, 레벨, 레이어가 같으면 같은 풀을 쓴다
    wstring Make_BucketKey(const EffectInstancePool::AcquireDesc& desc)
    {
        return to_wstring(desc.layerLevelIndex) + L'|' + desc.layerTag + L'|' + Normalize_EffectName(desc.effectName);
    }

    // 레벨이 정리되면 레이어가 인스턴스를 파괴하고, 풀에는 껍데기만 남는다
    bool Is_DestroyedByLayer(const Shared<EffectInstance>& instance)
    {
        return nullptr == instance->Get_Transform();
    }
}

HRESULT EffectInstancePool::Acquire(const AcquireDesc& desc, EffectHandle& outHandle)
{
    const uint32 bucketIndex = Find_OrAdd_Bucket(desc);
    Bucket& bucket = _buckets[bucketIndex];

    Shared<const EffectDefinition> definition = Resolve_Definition(desc, bucket);
    CHECK_NULL(definition, E_FAIL);

    uint32 slotIndex = Pop_Free(bucket);
    if (kNoSlot != slotIndex && Is_DestroyedByLayer(bucket.slots[slotIndex].instance))
    {
        // 레벨이 정리된 프레임에는 파괴된 인스턴스가 아직 대기 목록에 남아 있을 수 있다
        Clear_DestroyedSlots(bucket);
        slotIndex = Pop_Free(bucket);
    }

    if (kNoSlot == slotIndex)
    {
        // 용량이 모자란 경우. 이펙트가 빠지지 않도록 하나 늘리되, Reserve()로 용량을 맞춰야 할 대상으로 센다
        LOG_DEBUG(
            "[EffectPool] capacity exceeded. effect={}, level={}, capacity={}",
            String::ToString(desc.effectName),
            desc.layerLevelIndex,
            bucket.slots.size());

        CHECK_FAILED(Create_Instance(bucket, desc, definition), E_FAIL);
        ++_growCount;

        slotIndex = Pop_Free(bucket);
    }

    PoolSlot& slot = bucket.slots[slotIndex];
    slot.inUse = true;
    slot.autoReleaseOnFinished = desc.autoReleaseOnFinished;
    if (0 == ++_nextSerial)
        ++_nextSerial;
    slot.serial = _nextSerial;
    ++bucket.inUseCount;

    // 정의를 직접 넘긴 요청은 그 정의로 재생해야 한다. 에디터 프리뷰가 고친 정의를 같은 이름으로 넘긴다
    if (desc.definition && slot.definition != definition)
    {
        if (FAILED(slot.instance->Reload_Definition(definition)))
        {
            --bucket.inUseCount;
            Destroy_Instance(slot, bucket.layerLevelIndex);
            return E_FAIL;
        }

        slot.definition = definition;
    }

    // 준비에 실패한 것을 빌려 준 상태로 두면 아무도 반환하지 못한다
    if (FAILED(Play_Instance(desc, definition, slot.instance)))
    {
        Return_Slot(bucket, slotIndex);
        return E_FAIL;
    }

    Fill_Handle(desc, definition, slot.instance, outHandle);
    outHandle.bucketIndex = bucketIndex;
    outHandle.slotIndex = slotIndex;
    outHandle.serial = slot.serial;

    return S_OK;
}

void EffectInstancePool::Release(const EffectHandle& handle)
{
    if (nullptr == handle.effectObject)
        return;

    // 이미 반환했거나 레벨 정리로 사라진 자리의 핸들은 무시한다
    if (nullptr == Find_InUseSlot(handle))
    {
        LOG_DEBUG("[EffectPool] release skipped. stale handle. key={}", String::ToString(handle.effectName));
        return;
    }

    Return_Slot(_buckets[handle.bucketIndex], handle.slotIndex);
}

void EffectInstancePool::Release_Finished()
{
    for (Bucket& bucket : _buckets)
    {
        Clear_DestroyedSlots(bucket);

        if (0 == bucket.inUseCount)
            continue;

        for (uint32 slotIndex = 0; slotIndex < bucket.slots.size(); ++slotIndex)
        {
            const PoolSlot& slot = bucket.slots[slotIndex];
            if (!slot.inUse)
                continue;
            if (!slot.autoReleaseOnFinished)
                continue;

            if (!slot.instance->Is_Finished())
                continue;

            Return_Slot(bucket, slotIndex);
        }
    }
}

void EffectInstancePool::Clear()
{
    for (Bucket& bucket : _buckets)
    {
        for (PoolSlot& slot : bucket.slots)
        {
            if (slot.instance)
                slot.instance->Stop();
        }
    }

    _buckets.clear();
    _bucketIndexByKey.clear();
}

HRESULT EffectInstancePool::Reserve(const AcquireDesc& desc, uint32 capacity, uint32 maxCreateCount, ReserveResult* outResult)
{
    if (nullptr != outResult)
        *outResult = {};

    if (desc.effectName.empty() || desc.layerTag.empty() || capacity == 0)
        return E_FAIL;

    Bucket& bucket = _buckets[Find_OrAdd_Bucket(desc)];
    Shared<const EffectDefinition> definition = Resolve_Definition(desc, bucket);
    CHECK_NULL(definition, E_FAIL);

    Clear_DestroyedSlots(bucket);

    // 빌려 나간 것도 용량에 포함한다
    const uint32 existingCount = static_cast<uint32>(ranges::count_if(
        bucket.slots,
        [](const PoolSlot& slot)
        {
            return nullptr != slot.instance;
        }));
    if (nullptr != outResult)
        outResult->existingCount = existingCount;

    if (existingCount >= capacity || maxCreateCount == 0)
        return S_OK;

    const uint32 createCount = min(capacity - existingCount, maxCreateCount);
    bucket.slots.reserve(capacity);

    for (uint32 i = 0; i < createCount; ++i)
    {
        CHECK_FAILED(Create_Instance(bucket, desc, definition), E_FAIL);

        if (nullptr != outResult)
            ++outResult->createdCount;
    }

    return S_OK;
}

HRESULT EffectInstancePool::Reload_Definition(const AcquireDesc& desc, EffectHandle& handle)
{
    PoolSlot* slot = Find_InUseSlot(handle);
    CHECK_NULL(slot, E_FAIL);

    // 자리는 풀을 옮길 수 없다. 이름, 레벨, 레이어가 달라졌다면 반환하고 다시 빌려야 한다
    const Bucket& bucket = _buckets[handle.bucketIndex];
    if (bucket.effectName != Normalize_EffectName(desc.effectName) ||
        bucket.layerLevelIndex != desc.layerLevelIndex ||
        bucket.layerTag != desc.layerTag)
        return E_FAIL;

    // 다시 불러오라는 요청이므로 Bucket에 둔 정의를 쓰지 않고 파일을 새로 읽는다
    Shared<const EffectDefinition> definition =
        desc.definition ? desc.definition : EffectAssetRuntimeLoader::Load_DefinitionByName(desc.effectName);
    CHECK_NULL(definition, E_FAIL);

    CHECK_FAILED(slot->instance->Reload_Definition(definition), E_FAIL);

    slot->definition = definition;
    slot->autoReleaseOnFinished = desc.autoReleaseOnFinished;

    CHECK_FAILED(Play_Instance(desc, definition, slot->instance), E_FAIL);
    Fill_Handle(desc, definition, slot->instance, handle);

    return S_OK;
}

void EffectInstancePool::Discard_Idle(const wstring& effectName)
{
    for (Bucket& bucket : _buckets)
    {
        if (bucket.effectName == Normalize_EffectName(effectName))
            Discard_IdleSlots(bucket);
    }
}

uint32 EffectInstancePool::Discard_AllIdle()
{
    uint32 discardedCount = 0;

    for (Bucket& bucket : _buckets)
        discardedCount += Discard_IdleSlots(bucket);

    return discardedCount;
}

EffectInstancePool::DebugSummary EffectInstancePool::Get_DebugSummary() const
{
    DebugSummary summary{};
    summary.growCount = _growCount;

    for (const Bucket& bucket : _buckets)
    {
        for (const PoolSlot& slot : bucket.slots)
        {
            if (nullptr == slot.instance)
                continue;

            ++summary.totalCount;
            if (slot.inUse)
                ++summary.inUseCount;
            else
                ++summary.idleCount;
        }
    }

    return summary;
}

string EffectInstancePool::Build_DebugActiveEffectBreakdown(uint32 maxItems) const
{
    struct EffectCount
    {
        wstring effectName{};
        uint32 count = 0;
    };

    // 같은 이펙트가 레벨, 레이어별로 풀이 나뉘어 있어도 이름 하나로 합쳐서 보여 준다
    vector<EffectCount> counts{};
    for (const Bucket& bucket : _buckets)
    {
        if (0 == bucket.inUseCount)
            continue;

        auto found = ranges::find_if(
            counts,
            [&bucket](const EffectCount& effectCount)
            {
                return effectCount.effectName == bucket.effectName;
            });

        if (found != counts.end())
        {
            found->count += bucket.inUseCount;
            continue;
        }

        counts.push_back(EffectCount{ bucket.effectName, bucket.inUseCount });
    }

    if (counts.empty())
        return "<none>";

    ranges::sort(
        counts,
        [](const EffectCount& lhs, const EffectCount& rhs)
        {
            if (lhs.count != rhs.count)
                return lhs.count > rhs.count;
            return lhs.effectName < rhs.effectName;
        });

    const uint32 outputCount = maxItems == 0
                               ? static_cast<uint32>(counts.size())
                               : min(maxItems, static_cast<uint32>(counts.size()));

    string result{};
    for (uint32 i = 0; i < outputCount; ++i)
    {
        if (i > 0)
            result += ", ";

        result += String::ToString(counts[i].effectName);
        result += ":";
        result += to_string(counts[i].count);
    }

    if (outputCount < counts.size())
        result += ", ...";

    return result;
}

Shared<const EffectDefinition> EffectInstancePool::Resolve_Definition(const AcquireDesc& desc, Bucket& bucket)
{
    // 에디터 프리뷰는 고친 정의를 직접 넘긴다
    if (desc.definition)
        return desc.definition;

    // 정의 파일은 Bucket마다 처음 한 번만 읽는다. 매번 읽으면 빌려줄 때마다 JSON을 다시 파싱한다
    if (nullptr == bucket.definition)
        bucket.definition = EffectAssetRuntimeLoader::Load_DefinitionByName(desc.effectName);

    return bucket.definition;
}

uint32 EffectInstancePool::Find_OrAdd_Bucket(const AcquireDesc& desc)
{
    const auto [iter, isNew] = _bucketIndexByKey.try_emplace(Make_BucketKey(desc), static_cast<uint32>(_buckets.size()));
    if (isNew)
    {
        Bucket bucket{};
        bucket.effectName = Normalize_EffectName(desc.effectName);
        bucket.layerLevelIndex = desc.layerLevelIndex;
        bucket.layerTag = desc.layerTag;
        _buckets.push_back(move(bucket));
    }

    return iter->second;
}

HRESULT EffectInstancePool::Create_Instance(
    Bucket& bucket,
    const AcquireDesc& desc,
    const Shared<const EffectDefinition>& definition)
{
    Shared<EffectInstance> instance{};
    CHECK_FAILED(Spawn_NewInstance(desc, definition, instance), E_FAIL);

    // 만든 프레임에 BeginPlay까지 끝내 둔다. 그러지 않으면 다음 프레임의 첫 BeginPlay에서 한 번 더 재생되기 때문
    if (FAILED(Play_Instance(desc, definition, instance)) ||
        FAILED(instance->Try_BeginPlay()))
    {
        instance->Stop();
        GAME->Remove_GameObject(bucket.layerLevelIndex, static_pointer_cast<GameObject>(instance));
        return E_FAIL;
    }

    instance->Stop();

    // 지워져 비어 있는 자리가 있으면 그 자리를 다시 쓴다
    auto vacant = ranges::find_if(
        bucket.slots,
        [](const PoolSlot& slot)
        {
            return nullptr == slot.instance;
        });
    if (vacant == bucket.slots.end())
        vacant = bucket.slots.insert(bucket.slots.end(), PoolSlot{});

    vacant->instance = instance;
    vacant->definition = definition;
    Push_Free(bucket, static_cast<uint32>(vacant - bucket.slots.begin()));

    return S_OK;
}

HRESULT EffectInstancePool::Spawn_NewInstance(
    const AcquireDesc& desc,
    const Shared<const EffectDefinition>& definition,
    Shared<EffectInstance>& outInstance)
{
    EffectInstanceDesc instanceDesc{};
    instanceDesc.definition = definition;
    instanceDesc.position = desc.worldPosition;
    instanceDesc.scale = desc.scale;

    Shared<GameObject> spawnedObject{};
    const HRESULT addResult = GAME->Add_GameObject(
        ETOI(LevelType::Static),
        L"GameObject_EffectInstance",
        desc.layerLevelIndex,
        desc.layerTag,
        spawnedObject,
        &instanceDesc
    );
    if (FAILED(addResult))
    {
        LOG_WARN(
            "[EffectPool] Add_GameObject failed: hr={}, effect={}, level={}, layer={}",
            addResult,
            String::ToString(desc.effectName),
            desc.layerLevelIndex,
            String::ToString(desc.layerTag)
        );
        return E_FAIL;
    }

    outInstance = dynamic_pointer_cast<EffectInstance>(spawnedObject);
    if (nullptr == outInstance)
    {
        LOG_WARN(
            "[EffectPool] spawned object is not EffectInstance: effect={}, object={}",
            String::ToString(desc.effectName),
            static_cast<const void*>(spawnedObject.get())
        );
        return E_FAIL;
    }

    return S_OK;
}

HRESULT EffectInstancePool::Play_Instance(
    const AcquireDesc& desc,
    const Shared<const EffectDefinition>& definition,
    const Shared<EffectInstance>& instance)
{
    instance->Bind_TrailSampleProvider(desc.trailSampleProvider, desc.trailSampleGroupKey);
    instance->Bind_SourcePointSampleProvider(desc.sourcePointSampleProvider, desc.sourcePointGroupKey);
    instance->Bind_RibbonSourcePointSampleProvider(desc.ribbonSourcePointSampleProvider);
    instance->Set_Name(Make_EffectInstanceDisplayName(desc, definition));

    const Shared<TransformCom> transform = instance->Get_Transform();
    CHECK_NULL(transform, E_FAIL);
    transform->Set_WorldPosition(desc.worldPosition);
    transform->Set_WorldRotationQuaternion(desc.worldRotation);
    transform->Set_Scale(desc.scale);

    instance->Set_PlaybackSpeed(desc.playbackSpeed);
    CHECK_FAILED(instance->Reset(), E_FAIL);
    CHECK_FAILED(instance->Play(), E_FAIL);
    return S_OK;
}

void EffectInstancePool::Fill_Handle(
    const AcquireDesc& desc,
    const Shared<const EffectDefinition>& definition,
    const Shared<EffectInstance>& instance,
    EffectHandle& outHandle) const
{
    outHandle.effectObject = static_pointer_cast<GameObject>(instance);
    outHandle.effectName = desc.effectName;
    outHandle.requiresManualRelease = false;

    for (const EffectEmitterDefinition& emitter : definition->emitters)
    {
        if (!emitter.enabled)
            continue;

        if (emitter.kind == EffectEmitterKind::Trail ||
            emitter.kind == EffectEmitterKind::Ribbon ||
            emitter.kind == EffectEmitterKind::SourceHistorySpriteTrail)
        {
            outHandle.requiresManualRelease = true;
            return;
        }
    }
}

void EffectInstancePool::Push_Free(Bucket& bucket, uint32 slotIndex)
{
    bucket.slots[slotIndex].nextFree = bucket.firstFree;
    bucket.firstFree = slotIndex;
}

uint32 EffectInstancePool::Pop_Free(Bucket& bucket)
{
    const uint32 slotIndex = bucket.firstFree;
    if (kNoSlot == slotIndex)
        return kNoSlot;

    PoolSlot& slot = bucket.slots[slotIndex];
    bucket.firstFree = slot.nextFree;
    slot.nextFree = kNoSlot;

    return slotIndex;
}

void EffectInstancePool::Rebuild_FreeList(Bucket& bucket)
{
    bucket.firstFree = kNoSlot;

    // 뒤에서부터 넣어, 앞 번호의 자리가 먼저 나가게 한다
    for (uint32 slotIndex = static_cast<uint32>(bucket.slots.size()); slotIndex-- > 0;)
    {
        const PoolSlot& slot = bucket.slots[slotIndex];
        if (nullptr != slot.instance && !slot.inUse)
            Push_Free(bucket, slotIndex);
    }
}

EffectInstancePool::PoolSlot* EffectInstancePool::Find_InUseSlot(const EffectHandle& handle)
{
    if (0 == handle.serial)
        return nullptr;
    if (handle.bucketIndex >= _buckets.size())
        return nullptr;

    vector<PoolSlot>& slots = _buckets[handle.bucketIndex].slots;
    if (handle.slotIndex >= slots.size())
        return nullptr;

    PoolSlot& slot = slots[handle.slotIndex];
    if (!slot.inUse || slot.serial != handle.serial)
        return nullptr;

    return &slot;
}

void EffectInstancePool::Return_Slot(Bucket& bucket, uint32 slotIndex)
{
    PoolSlot& slot = bucket.slots[slotIndex];
    slot.instance->Stop();
    slot.inUse = false;
    slot.serial = 0;
    --bucket.inUseCount;

    Push_Free(bucket, slotIndex);
}

void EffectInstancePool::Destroy_Instance(PoolSlot& slot, uint32 layerLevelIndex)
{
    slot.instance->Stop();
    GAME->Remove_GameObject(layerLevelIndex, static_pointer_cast<GameObject>(slot.instance));
    slot = PoolSlot{};
}

uint32 EffectInstancePool::Discard_IdleSlots(Bucket& bucket)
{
    uint32 discardedCount = 0;

    for (PoolSlot& slot : bucket.slots)
    {
        if (nullptr == slot.instance || slot.inUse)
            continue;

        Destroy_Instance(slot, bucket.layerLevelIndex);
        ++discardedCount;
    }

    // 대기 중이던 것을 전부 지웠으므로 대기 목록도 빈다
    bucket.firstFree = kNoSlot;

    return discardedCount;
}

void EffectInstancePool::Clear_DestroyedSlots(Bucket& bucket)
{
    bool hasCleared = false;
    bool hasInstance = false;

    for (PoolSlot& slot : bucket.slots)
    {
        if (nullptr == slot.instance)
            continue;

        if (!Is_DestroyedByLayer(slot.instance))
        {
            hasInstance = true;
            continue;
        }

        if (slot.inUse)
            --bucket.inUseCount;

        slot = PoolSlot{};
        hasCleared = true;
    }

    if (!hasCleared)
        return;

    // 레벨이 통째로 정리된 경우. 자리 배열까지 비워 다음 Reserve()가 처음부터 채우게 한다
    if (!hasInstance)
    {
        bucket.slots.clear();
        bucket.firstFree = kNoSlot;
        return;
    }

    Rebuild_FreeList(bucket);
}

Unique<EffectInstancePool> EffectInstancePool::Create()
{
    return make_unique<EffectInstancePool>();
}

void EffectInstancePool::Free()
{
    Clear();

    __super::Free();
}

NS_END
