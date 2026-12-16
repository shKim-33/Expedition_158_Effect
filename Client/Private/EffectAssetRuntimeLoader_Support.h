#pragma once
#include "EffectAssetRuntimeLoader.h"
#include "EffectRuntime_Lowering.h"

NS_BEGIN(Client)

// .effect.json을 EffectDefinition으로 바꾸는 로더의 cpp 파일들이 서로 부르는 함수 선언
// 한 cpp 안에서만 쓰는 함수는 여기에 두지 않고 그 cpp의 무명 namespace에 둔다
namespace EffectAssetRuntimeLoad
{
    // JSON 노드에서 값을 읽는다. 키가 없거나 타입이 다르면 fallbackValue를 돌려주거나 outValue를 그대로 둔다
    namespace Json
    {
        string To_LogPath(const fs::path& path);
        string Read_String(const json& node, const char* key, const string& fallbackValue = {});
        bool Read_Bool(const json& node, const char* key, bool fallbackValue = false);
        uint32 Read_UInt(const json& node, const char* key, uint32 fallbackValue = 0u);
        float Read_Float(const json& node, const char* key, float fallbackValue = 0.f);
        void Read_Vec2(const json& node, Vec2& outValue);
        void Read_Vec3(const json& node, Vec3& outValue);
        void Read_Vec4(const json& node, Vec4& outValue);
        void Read_Color(const json& node, Color& outValue);

        template <typename EnumType>
        void Read_Enum(const json& node, const char* key, EnumType& outValue)
        {
            const string token = Read_String(node, key);
            if (token.empty())
                return;

            const optional<EnumType> parsed = magic_enum::enum_cast<EnumType>(token);
            if (parsed.has_value())
                outValue = parsed.value();
        }

        void Read_UVAxisPolicy(
            const json& node,
            const char* key,
            EffectTextureUVTilingMode legacyMode,
            EffectMaterialUVAxisPolicy& outPolicy,
            EffectTextureUVTilingMode& outCompatibleMode);
        void Apply_SortPayload(const json& data, EffectRequiredSortRuntimeDesc& sortDesc);
        PointParticleRandomSeedRuntimeDesc Read_RandomSeedDesc(const json& moduleData);
        PointParticleRandomSeedRuntimeDesc Read_DistributionRandomSeedDesc(const json& distribution, const json* legacyModuleData = nullptr);
    }

    // 에디터가 저장한 분포(상수, 범위, 커브)를 이미터가 쓰는 최솟값·최댓값과 고정 개수의 커브 키로 바꾼다
    namespace Curves
    {
        const json* Find_DistributionPayload(const json& distribution);
        float Evaluate_FloatDistributionMin(const json& distribution, float fallbackValue);
        float Evaluate_FloatDistributionMax(const json& distribution, float fallbackValue);
        Vec2 Evaluate_Vector2DistributionMin(const json& distribution, const Vec2& fallbackValue);
        Vec2 Evaluate_Vector2DistributionMax(const json& distribution, const Vec2& fallbackValue);
        Vec3 Evaluate_Vector3DistributionMin(const json& distribution, const Vec3& fallbackValue);
        Vec3 Evaluate_Vector3DistributionMax(const json& distribution, const Vec3& fallbackValue);
        Vec4 Evaluate_ColorDistributionMin(const json& distribution, const Vec4& fallbackValue);
        Vec4 Evaluate_ColorDistributionMax(const json& distribution, const Vec4& fallbackValue);
        Vec4 Evaluate_ColorOverLifeEndpointColorMin(const json& distribution, const Vec4& fallbackValue);
        Vec4 Evaluate_ColorOverLifeEndpointColorMax(const json& distribution, const Vec4& fallbackValue);
        float Evaluate_ColorOverLifeEndpointAlphaMin(const json& distribution, float fallbackValue);
        float Evaluate_ColorOverLifeEndpointAlphaMax(const json& distribution, float fallbackValue);
        float Resolve_CurveInterpolationMode(const json& key);

        void Fill_ColorOverLifeCurvePayload(PointParticleColorOverLifeCurveDesc& desc, const json& colorOverLife);
        void Set_CurveComponent(Vec4& valuesBlock0, Vec4& valuesBlock1, uint32 index, float value);
        void Fill_FloatCurvePayload(PointParticleFloatCurveRuntimeDesc& desc, const json& distribution, float fallbackValue);
        void Fill_SubUVFrameCurvePayload(PointParticleSubUVFrameOverLifeDesc& desc, const json& frameIndex);
        void Fill_SizeByLifePayload(PointParticleSizeByLifeDesc& desc, const json& sizeByLife);
        void Fill_BeamEnvelopeOverLifePayload(EffectBeamEnvelopeOverLifeRuntimeDesc& desc, const json& beamEnvelopeOverLife);
        void Fill_SpriteTiltPayload(PointParticleSpriteTiltDesc& desc, const json* spriteTilt, const json* spriteTiltOverLife);
        void Fill_RotationOverLifePayload(PointParticleRotationDesc& desc, const json& rotationOverLife);
        void Fill_RotationRateScaleByLifePayload(PointParticleRotationDesc& desc, const json& rotationRateScaleByLife);
        void Fill_VelocityScaleByLifePayload(PointParticleMotionDesc& desc, const json& velocityOverLife);
        void Fill_VelocityScaleByLifeChannelPayload(PointParticleFloatCurveRuntimeDesc& desc, const json& velocityOverLife);
        void Fill_VelocityConePayload(PointParticleMotionDesc& desc, const json& velocityCone);
        void Fill_AccelerationCurvePayload(PointParticleMotionDesc& desc, const json& distribution);
        void Fill_OrbitOverLifePayload(EffectOrbitOverLifeRuntimeDesc& desc, const json& orbitOverLife);
        void Fill_PlaneRadialLocationPayload(PointParticlePlaneRadialLocationDesc& desc, const json& planeRadialLocation);
        void Fill_CylinderLocationPayload(PointParticleCylinderLocationDesc& desc, const json& cylinderLocation);
        void Fill_SphereRadialOrientationPayload(PointParticleSphereRadialOrientationDesc& desc, const json& sphereRadialOrientation);
        void Fill_PlaneRadialOrientationPayload(PointParticlePlaneRadialOrientationDesc& desc, const json& planeRadialOrientation);
        void Fill_CylinderOrientationPayload(PointParticleCylinderOrientationDesc& desc, const json& cylinderOrientation);
        void Fill_MeshVector3CurvePayload(MeshVector3CurveRuntimeDesc& desc, const json& distribution, const Vec3& fallbackValue);
    }

    // 머티리얼 JSON을 이미터 설정의 머티리얼 부분으로 옮긴다
    namespace Material
    {
        void Apply_MaterialPayload(const json& material, EffectRequiredMaterialRuntimeDesc& materialDesc);
        void Fill_MaterialScalarModulationPayload(EffectMaterialScalarModulationRuntimeDesc& desc, const json& materialScalarModulation);
        void Fill_CoreColorRgbModulationPayload(EffectMaterialCoreColorRgbModulationRuntimeDesc& desc, const json& materialScalarModulation);
        void Fill_MaterialVec2ModulationPayload(EffectMaterialVec2ModulationRuntimeDesc& desc, const json& materialScalarModulation);
    }

    // 이미터 JSON 하나를 종류에 맞는 EffectEmitterDefinition으로 바꾼다. 필수 값이 없어 만들 수 없으면 false다
    namespace Emitters
    {
        string Resolve_RendererType(const json& emitter);

        bool Build_EmitterDefinition(const json& emitter, EffectEmitterDefinition& outDefinition);
        bool Build_TrailEmitterDefinition(const json& emitter, EffectEmitterDefinition& outDefinition);
        bool Build_SourceHistoryRibbonEmitterDefinition(const json& emitter, EffectEmitterDefinition& outDefinition);
        bool Build_SourceHistorySpriteTrailEmitterDefinition(const json& emitter, EffectEmitterDefinition& outDefinition);
        bool Build_BeamEmitterDefinition(const json& emitter, EffectEmitterDefinition& outDefinition);
        bool Build_MeshEmitterDefinition(const json& emitter, EffectEmitterDefinition& outDefinition);
    }
}

NS_END
