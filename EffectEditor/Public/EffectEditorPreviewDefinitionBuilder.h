#pragma once

#include "EffectAuthoring_Types.h"
#include "EffectRuntime_Types.h"

// 에디터에서 작성 중인 이미터를 미리보기 재생용 EffectDefinition으로 바꾼다. 꺼 둔 이미터는 빠진다
namespace EffectEditor::PreviewDefinition
{
Shared<const EffectDefinition> Build_EffectDefinition(const vector<AuthoringEmitter>& emitters, const HistoryBudgetData& historyBudget, bool includeTrail);
Shared<const EffectDefinition> Build_TrailEffectDefinition(const vector<AuthoringEmitter>& emitters, const HistoryBudgetData& historyBudget);
}
