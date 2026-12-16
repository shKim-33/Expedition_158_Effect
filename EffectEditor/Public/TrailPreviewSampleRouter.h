#pragma once

#include "EffectRuntime_Types.h"

NS_BEGIN(EffectEditor)

// 미리보기 이펙트에 넘기는 위치 공급자. 에디터에서 고른 캐릭터(플레이어 또는 몬스터)의 공급자에게 요청을 넘긴다
// Trail 미리보기가 꺼져 있으면 위치를 주지 않는다
class TrailPreviewSampleRouter final : public IEffectTrailSampleProvider, public IEffectSourcePointSampleProvider
{
public:
    void Bind_PlayerProviders(
        const Weak<IEffectTrailSampleProvider>& trailProvider,
        const Weak<IEffectSourcePointSampleProvider>& sourceProvider);
    void Bind_MonsterProviders(
        const Weak<IEffectTrailSampleProvider>& trailProvider,
        const Weak<IEffectSourcePointSampleProvider>& sourceProvider);

    bool Try_GetTrailSample(EffectTrailSample& outSample) const override;
    bool Try_GetSourcePointSample(EffectSourcePointSample& outSample) const override;

private:
    Weak<IEffectTrailSampleProvider> Resolve_TrailProvider() const;
    Weak<IEffectSourcePointSampleProvider> Resolve_SourceProvider() const;

private:
    Weak<IEffectTrailSampleProvider> _playerTrailProvider{};
    Weak<IEffectSourcePointSampleProvider> _playerSourceProvider{};
    Weak<IEffectTrailSampleProvider> _monsterTrailProvider{};
    Weak<IEffectSourcePointSampleProvider> _monsterSourceProvider{};
};

NS_END
