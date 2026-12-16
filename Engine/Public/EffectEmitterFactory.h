#pragma once

#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)

class EffectEmitter;

// Engine이 Client의 이미터 클래스를 몰라도 만들 수 있게 이어 주는 창구
// Client가 시작할 때 만드는 함수를 등록하고, EffectInstance가 그 함수로 이미터를 만든다
class ENGINE_DLL EffectEmitterFactory final
{
public:
    using CreateEmitterFn = Shared<EffectEmitter>(*)(const EffectEmitterDefinition& emitterDefinition);

public:
    static void Register_CreateEmitterFn(CreateEmitterFn createEmitterFn);
    static Shared<EffectEmitter> Create_EffectEmitter(const EffectEmitterDefinition& emitterDefinition);
};

NS_END
