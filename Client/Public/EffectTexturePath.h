#pragma once

#include "Client_Defines.h"

// 이펙트 텍스처의 GUID나 에셋 상대 경로를 실제 파일 경로로 바꾼다. 못 찾으면 모두 빈 문자열을 돌려준다
namespace Client::EffectTexturePath
{
wstring Resolve_ByGuid(const string& textureGuid);

wstring Resolve_ByPath(const string& texturePath);

wstring Resolve(const string& textureGuid, const string& texturePath);

wstring Resolve_WithWarning(const char* ownerName, const char* slotName, const string& textureGuid, const string& texturePath);

bool Is_SamePath(const wstring& lhs, const wstring& rhs);
}
