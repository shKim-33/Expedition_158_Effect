#include "EffectEmitterRegistration.h"

#include "ComputeGeneratedBeamEmitter.h"
#include "ComputeSourceHistoryRibbonEmitter.h"
#include "ComputeSourceHistorySpriteTrailEmitter.h"
#include "ComputeSpriteEmitter.h"
#include "ComputeTrailEmitter.h"
#include "EffectEmitterFactory.h"
#include "GameInstance.h"

NS_BEGIN(Client)

namespace
{
    // 정의에서 DescType 설정을 꺼내 prototypeTag 프로토타입을 복제한다
    // 렌더 레이어는 이미터 설정이 아니라 정의가 들고 있어서, 설정을 복사한 뒤 그 값만 덮어써서 넘긴다
    template <typename DescType>
    Shared<EffectEmitter> Clone_Emitter(const EffectEmitterDefinition& emitterDefinition, const wchar_t* prototypeTag)
    {
        const auto* desc = get_if<DescType>(&emitterDefinition.concreteDesc);
        if (nullptr == desc)
            return nullptr;

        DescType concreteDesc = *desc;
        concreteDesc.renderLayerOverride = emitterDefinition.renderLayerOverride;
        const Shared<GameObject> clonedObject = dynamic_pointer_cast<GameObject>(
            GAME->Clone_Prototype(Prototype::GameObject, ETOI(LevelType::Static), prototypeTag, &concreteDesc)
        );
        if (nullptr == clonedObject)
        {
            LOG_WARN(
                "Effect emitter prototype missing: failed to clone '{}'. emitter='{}'",
                String::ToString(prototypeTag),
                emitterDefinition.name
            );
        }

        return dynamic_pointer_cast<EffectEmitter>(clonedObject);
    }

    Shared<EffectEmitter> Create_ClientEffectEmitter(const EffectEmitterDefinition& emitterDefinition)
    {
        switch (emitterDefinition.kind)
        {
        case EffectEmitterKind::Sprite:
            return Clone_Emitter<ComputeSpriteEmitterDesc>(emitterDefinition, L"GameObject_Effect_ComputeSpriteEmitter");
        case EffectEmitterKind::Trail:
            return Clone_Emitter<ComputeTrailEmitterDesc>(emitterDefinition, L"GameObject_Effect_ComputeTrailEmitter");
        case EffectEmitterKind::Ribbon:
            return Clone_Emitter<ComputeSourceHistoryRibbonEmitterDesc>(emitterDefinition, L"GameObject_Effect_ComputeSourceHistoryRibbonEmitter");
        case EffectEmitterKind::SourceHistorySpriteTrail:
            return Clone_Emitter<ComputeSourceHistorySpriteTrailEmitterDesc>(
                emitterDefinition,
                L"GameObject_Effect_ComputeSourceHistorySpriteTrailEmitter"
            );
        case EffectEmitterKind::Beam:
            return Clone_Emitter<ComputeBeamEmitterDesc>(emitterDefinition, L"GameObject_Effect_ComputeGeneratedBeamEmitter");
        case EffectEmitterKind::Mesh:
            return Clone_Emitter<MeshEmitterDesc>(emitterDefinition, L"GameObject_Effect_MeshEmitter");
        default:
            return nullptr;
        }
    }
}

void Register_ClientEffectEmitters()
{
    EffectEmitterFactory::Register_CreateEmitterFn(&Create_ClientEffectEmitter);
}

NS_END
