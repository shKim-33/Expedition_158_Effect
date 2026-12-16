#pragma once
#include "EffectAuthoring_Types.h"

NS_BEGIN(EffectEditor)

// 모듈 종류마다 고정된 표시 정보와 편집 규칙. 파일에 저장하지 않고 코드 표에서 읽는다
struct AuthoringModuleMetadata
{
    string key{};
    wstring displayName{};
    wstring summary{};
    bool movable{ true };
    bool removable{ true };
    bool supportsSprite{ true };
    bool supportsTrail{ false };
    bool supportsBeam{ false };
};

const AuthoringModuleMetadata& Get_AuthoringModuleMetadata(AuthoringModuleType type);
void Apply_AuthoringModuleMetadata(AuthoringModule& module);

NS_END
