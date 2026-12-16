#pragma once

#include "Editor_Window.h"
#include "EffectAuthoring_Types.h"

NS_BEGIN(EffectEditor)

class Emitter_View;

// Trail, Ribbon 이미터가 쓰는 위치 기록의 예산을 소스 그룹별로 보여 주고 조정하는 창
class HistoryBudget_View final : public Editor_Window
{
public:
    HistoryBudget_View();
    ~HistoryBudget_View() override = default;

public:
    void Update(float timeDelta) override;
    void Render() override;
    void Open_Target(uint32 emitterId);

private:
    Shared<Emitter_View> Get_EmitterView() const;
    void Draw_SourceGroupSummary(Emitter_View& emitterView);

private:
    optional<uint32> _pendingFocusEmitterId{};
    optional<uint32> _highlightEmitterId{};
    string _selectedSourceGroupId{};
    float _highlightTimer{ 0.f };

public:
    static Shared<HistoryBudget_View> Create();
};

NS_END
