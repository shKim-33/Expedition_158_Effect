#pragma once

#include "AnimNotifyState.h"
#include "SourcePointSampleProvider_ByPart.h"

NS_BEGIN(Client)

// 애니메이션의 한 구간 동안 무기 같은 파츠의 한 점을 따라가는 이펙트(Ribbon, SpriteTrail)를 재생하는 notify
// 구간이 시작될 때 재생하고 끝날 때 멈춘다. 따라갈 점은 아래 설정으로 정해 EffectCom에 넘긴다
class ANS_SourceHistoryEffect : public AnimNotifyState
{
    GENERATED_ANIM_NOTIFY_STATE(ANS_SourceHistoryEffect)

public:
    ANS_SourceHistoryEffect() = default;
    ~ANS_SourceHistoryEffect() override = default;

public:
    string Get_TypeName() const override { return "ANS_SourceHistoryEffect"; }

    void On_Begin(const AnimNotifyContext& context) override;
    void On_Tick(const AnimNotifyContext& context) override;
    void On_End(const AnimNotifyContext& context) override;
    void From_Json(const json& data) override;

private:
    wstring _effectName{};
    wstring _partTag = L"Part_Weapon";
    wstring _layerTag = L"Layer_Effect";
    SourceHistorySourceBindingMode _sourceBindingMode{ SourceHistorySourceBindingMode::WeaponAnchor };
    string _socketName{};
    string _sourceHistoryAnchorName{ "Source" };
    Vec3 _sourceHistoryLocalOffset{ Vec3::Zero };
};

NS_END
