#pragma once

#include <string_view>
#include "EffectAuthoring_Types.h"

NS_BEGIN(EffectEditor)

// 에디터 입력 칸에서 막아 둘 값의 최소, 최대. hasMin, hasMax가 false인 쪽은 제한하지 않는다
struct AuthoringValueRange
{
    bool hasMin{};
    bool hasMax{};
    float minValue{};
    float maxValue{};
};

const AuthoringValueRange* Find_AuthoringValueRange(AuthoringModuleType moduleType, std::string_view fieldId);

NS_END
