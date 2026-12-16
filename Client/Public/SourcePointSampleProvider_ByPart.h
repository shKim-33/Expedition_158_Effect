#pragma once

#include "Client_Defines.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Client)

class EffectCom;

// 파츠의 어느 점을 따라갈지. 숫자는 notify JSON에 그대로 저장되므로 바꾸지 않는다
enum class SourceHistorySourceBindingMode
{
    Socket = 1,       // 파츠의 소켓
    WeaponAnchor = 2, // 파츠에서 이름으로 찾는 앵커
    TrailAnchor = 3,  // 파츠의 Trail 앵커. 앵커 이름이 "Base"면 밑동, "Mid"면 가운데, 그 밖에는 끝점이다
};

// 이미터가 따라갈 점의 위치를 EffectCom을 통해 파츠에서 읽어 알려 준다
// EffectCom을 약한 참조로 들고 있어, 캐릭터가 먼저 사라지면 위치를 알려 주지 못하고 false를 돌려준다
class SourcePointSampleProvider_ByPart final : public IEffectSourcePointSampleProvider
{
public:
    SourcePointSampleProvider_ByPart(
        const Weak<EffectCom>& effectCom,
        wstring partTag,
        SourceHistorySourceBindingMode sourceBindingMode,
        string socketName,
        string sourceHistoryAnchorName,
        Vec3 sourceHistoryLocalOffset,
        Shared<bool> sampleEnabled = nullptr);
    ~SourcePointSampleProvider_ByPart() override = default;

public:
    bool Try_GetSourcePointSample(EffectSourcePointSample& outSample) const override;

private:
    Weak<EffectCom> _effectCom{};
    wstring _partTag{};
    SourceHistorySourceBindingMode _sourceBindingMode{ SourceHistorySourceBindingMode::WeaponAnchor };
    string _socketName{};
    string _sourceHistoryAnchorName{ "Source" };
    Vec3 _sourceHistoryLocalOffset{ Vec3::Zero };
    Shared<bool> _sampleEnabled{};
};

NS_END
