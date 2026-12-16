#pragma once

#include "EffectAuthoring_Types.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(EffectEditor)

// 머티리얼 미리보기에서 머티리얼 값 변조 모듈을 적용해 본 결과
struct MaterialScalarModulationPreviewResult
{
    EffectMaterialInstanceData material{};
    bool applied{ false };                 // 변조가 하나라도 적용됐으면 true
    bool skippedParticleLife{ false };     // 파티클 수명을 기준으로 하는 변조를 건너뛰었으면 true
};

using MaterialParameterModulationPreviewResult = MaterialScalarModulationPreviewResult;

const RequiredModuleData* Find_RequiredModuleData(const AuthoringEmitter& emitter);
const MaterialScalarModulationModuleData* Find_MaterialScalarModulationModuleData(const AuthoringEmitter& emitter);
EffectMaterialScalarModulationRuntimeDesc Build_MaterialScalarModulationRuntimeDesc(const MaterialScalarModulationModuleData& data);
EffectMaterialCoreColorRgbModulationRuntimeDesc Build_CoreColorRgbModulationRuntimeDesc(const MaterialScalarModulationModuleData& data);
EffectMaterialVec2ModulationRuntimeDesc Build_MaterialVec2ModulationRuntimeDesc(const MaterialScalarModulationModuleData& data);
MaterialParameterModulationPreviewResult Evaluate_MaterialParameterModulationPreview(
    const EffectMaterialInstanceData& baseMaterial,
    const EffectMaterialCoreColorRgbModulationRuntimeDesc& coreColorRgbModulation,
    const EffectMaterialVec2ModulationRuntimeDesc& vec2Modulation,
    const EffectMaterialScalarModulationRuntimeDesc& modulation,
    float previewPhase,
    uint32 effectPlaybackSeed,
    bool evaluateParticleLife);
MaterialScalarModulationPreviewResult Evaluate_MaterialScalarModulationPreview(
    const EffectMaterialInstanceData& baseMaterial,
    const EffectMaterialCoreColorRgbModulationRuntimeDesc& coreColorRgbModulation,
    const EffectMaterialVec2ModulationRuntimeDesc& vec2Modulation,
    const EffectMaterialScalarModulationRuntimeDesc& modulation,
    float previewPhase,
    uint32 effectPlaybackSeed,
    bool evaluateParticleLife);

NS_END
