#pragma once
#include "EffectAuthoring_Types.h"

NS_BEGIN(EffectEditor)

// 이펙트 에디터 문서를 JSON으로 바꾸고 다시 읽는다
class EffectAuthoringJsonSerializer final
{
public:
    static json To_Json(const EffectAuthoringDocument& document);
    static bool From_Json(const json& root, EffectAuthoringDocument& outDocument);
    static uint32 Find_NextAuthoringId(const EffectAuthoringDocument& document);

private:
    static constexpr int kEffectAuthoringJsonVersion{ 2 };

private:
    static json To_Json(const AuthoringModule& module);
    static json To_Json(const AuthoringEmitter& emitter);
    static bool From_Json(const json& root, AuthoringModule& outModule);
    static bool From_Json(const json& root, AuthoringEmitter& outEmitter);
    static uint32 Find_NextAuthoringId(const vector<AuthoringEmitter>& emitters);
    static AuthoringModuleData Make_DefaultModuleDataForRestore(AuthoringModuleType type);
};

NS_END
