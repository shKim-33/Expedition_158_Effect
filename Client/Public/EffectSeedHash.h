#pragma once

// 이펙트의 난수 시드를 계산하는 함수 모음
// Hash01은 HLSL의 Hash01(Shader_Compute_PointParticle.hlsl), Engine VIBufferCom_ComputePointParticle의 Hash01과 상수가 같아야 한다
// 다르면 같은 시드에서 CPU와 GPU가 서로 다른 값을 뽑는다

#include "Client_Defines.h"
#include "EffectRuntime_Types.h"

namespace Client::EffectSeed
{
inline uint32 Resolve_SeedSalt(const PointParticleRandomSeedRuntimeDesc& seed, uint32 effectPlaybackSeed)
{
    uint32 salt = seed.manualSeedEnabled ? seed.seed : 0u;
    if (seed.useInstanceSeed)
        salt += effectPlaybackSeed;
    return salt;
}

inline float Hash01(uint32 seed)
{
    seed ^= 2747636419u;
    seed *= 2654435769u;
    seed ^= seed >> 16;
    seed *= 2654435769u;
    seed ^= seed >> 16;
    return static_cast<float>(seed & 0x00FFFFFFu) / 16777215.f;
}
}
