#pragma once
#include "EffectRuntime_Types.h"

NS_BEGIN(Client)

// .effect.json 파일을 읽어 이펙트를 만드는 데 쓰는 EffectDefinition으로 바꾼다
class EffectAssetRuntimeLoader
{
public:
    EffectAssetRuntimeLoader() = delete;

public:
    static Shared<const EffectDefinition> Load_Definition(const wstring& effectAssetPath);
    static Shared<const EffectDefinition> Load_DefinitionByName(const wstring& effectName);
};

NS_END
