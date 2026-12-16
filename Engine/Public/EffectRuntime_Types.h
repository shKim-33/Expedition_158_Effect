#pragma once
#include <array>
#include <variant>
#include "EffectMaterial_Types.h"
#include "Engine_Typedef.h"
#include "GameObject.h"
#include "Particle_Types.h"

NS_BEGIN(Engine)

// 이펙트 안에 만들 수 있는 이미터 종류
enum class EffectEmitterKind : uint8
{
    Sprite,                   // 카메라를 보는 사각형 파티클
    Trail,                    // 두 점(base, tip)이 지나간 자리를 잇는 띠
    Ribbon,                   // 한 점이 지나간 자리를 카메라를 향한 띠로 잇는다
    SourceHistorySpriteTrail, // 한 점이 지나간 자리 위에 스프라이트 카드를 줄지어 찍는다
    Beam,                     // 지정한 시작점과 끝점 사이에 만들어 내는 띠(번개 등)
    Mesh,                     // 모델 메시를 파티클처럼 여러 개 그린다
};

// 이미터를 그릴 render group을 직접 정한다. Auto면 머티리얼과 이미터 종류에 따라 고른다
enum class EffectEmitterRenderLayerOverride : uint8
{
    Auto,
    UIEffect,
};

// 지나간 자리를 기록하는 이미터(Trail, Ribbon, SourceHistorySpriteTrail)의 샘플 수를 줄이는 품질 단계
// Full은 줄이지 않는다
enum class EffectHistoryBudgetPreset : uint8
{
    Full,
    High,
    Medium,
    Performance,
    Low,
};

enum class EffectHistoryBudgetPriority : uint8
{
    Core,
    Secondary,
    Decorative,
    Distortion,
};

enum class EffectHistoryBudgetDensityBias : uint8
{
    Dense,
    Normal,
    Sparse,
};

enum class EffectHistoryBudgetUpdateRate : uint8
{
    EveryFrame,
    Every2Frames,
};

enum class EffectHistoryBudgetFamily : uint8
{
    Trail,
    Ribbon,
    SourceHistorySpriteTrail,
    Distortion,
};

// 이펙트 하나에 적용하는 품질 설정
struct EffectHistoryBudgetRuntimeDesc
{
    EffectHistoryBudgetPreset preset{ EffectHistoryBudgetPreset::Full };
    bool preserveLength{ true };
    bool sharedSourceHistory{ true };
    // *DensityScale : 품질 단계 배율에 더 곱하는 이미터 종류별 배율
    float trailDensityScale{ 1.f };
    float spriteStampDensityScale{ 1.f };
    float ribbonDensityScale{ 1.f };
    float distortionDensityScale{ 1.f };
    EffectHistoryBudgetUpdateRate updateRate{ EffectHistoryBudgetUpdateRate::EveryFrame };
};

// 이미터 하나에 적용하는 품질 설정
struct EffectEmitterHistoryBudgetRuntimeDesc
{
    EffectHistoryBudgetPriority priority{ EffectHistoryBudgetPriority::Core };
    EffectHistoryBudgetDensityBias densityBias{ EffectHistoryBudgetDensityBias::Normal };
    float lengthScale{ 1.f };
};

// 품질 설정을 적용하기 전의 개수
struct EffectHistoryBudgetEffectiveInput
{
    EffectHistoryBudgetFamily family{ EffectHistoryBudgetFamily::Trail };
    uint32 sourceSampleCount{};
    uint32 renderSegmentCount{};
    uint32 spriteStampCount{};
};

// 품질 설정을 적용해 줄인 개수
struct EffectHistoryBudgetEffectiveDesc
{
    EffectHistoryBudgetFamily family{ EffectHistoryBudgetFamily::Trail };
    uint32 sourceSampleCount{};
    uint32 renderSegmentCount{};
    uint32 spriteStampCount{};
};

// 여러 이미터가 같은 위치 기록을 나눠 쓰는 묶음의 종류
enum class EffectHistorySourceGroupKind : uint8
{
    None,
    TrailPairHistory,
    SourcePointHistory,
};

struct EffectHistorySourceGroupKey
{
    EffectHistorySourceGroupKind kind{ EffectHistorySourceGroupKind::None };
    string stableId{};
};

// 묶음 하나에 적용할 기록 설정. EffectDefinition이 묶음마다 하나씩 가진다
struct EffectHistorySourceGroupBudgetDesc
{
    EffectHistorySourceGroupKind kind{ EffectHistorySourceGroupKind::None };
    string stableId{};
    bool confirmed{};

    uint32 sourceSampleCount{};
    float sampleLifetime{};
    float sampleSpacing{};
    float sampleInterval{};
    uint32 curveSubdivision{};
    bool smoothTangent{ true };
};

inline const EffectHistorySourceGroupBudgetDesc* Find_EffectHistorySourceGroupBudget(
    const vector<EffectHistorySourceGroupBudgetDesc>& budgets,
    EffectHistorySourceGroupKind kind,
    const string& stableId)
{
    for (const EffectHistorySourceGroupBudgetDesc& budget : budgets)
    {
        if (budget.kind == kind && budget.stableId == stableId)
            return &budget;
    }

    return nullptr;
}

inline float Resolve_EffectHistoryBudgetPresetScale(EffectHistoryBudgetPreset preset)
{
    switch (preset)
    {
    case EffectHistoryBudgetPreset::High:
        return 0.85f;
    case EffectHistoryBudgetPreset::Medium:
        return 0.7f;
    case EffectHistoryBudgetPreset::Performance:
        return 0.5f;
    case EffectHistoryBudgetPreset::Low:
        return 0.35f;
    case EffectHistoryBudgetPreset::Full:
    default:
        return 1.f;
    }
}

inline float Resolve_EffectHistoryBudgetFamilyScale(
    const EffectHistoryBudgetRuntimeDesc& budget,
    EffectHistoryBudgetFamily family)
{
    switch (family)
    {
    case EffectHistoryBudgetFamily::Ribbon:
        return budget.ribbonDensityScale;
    case EffectHistoryBudgetFamily::Distortion:
        return budget.distortionDensityScale;
    case EffectHistoryBudgetFamily::SourceHistorySpriteTrail:
    case EffectHistoryBudgetFamily::Trail:
    default:
        return budget.trailDensityScale;
    }
}

inline float Resolve_EffectHistoryBudgetBiasScale(EffectHistoryBudgetDensityBias bias)
{
    switch (bias)
    {
    case EffectHistoryBudgetDensityBias::Dense:
        return 1.25f;
    case EffectHistoryBudgetDensityBias::Sparse:
        return 0.75f;
    case EffectHistoryBudgetDensityBias::Normal:
    default:
        return 1.f;
    }
}

inline uint32 Scale_EffectHistoryBudgetCount(uint32 value, float scale)
{
    if (value == 0u)
        return 0u;

    const float scaled = static_cast<float>(value) * scale;
    return static_cast<uint32>(scaled + 0.999f) < 1u ? 1u : static_cast<uint32>(scaled + 0.999f);
}

inline EffectHistoryBudgetEffectiveDesc Compute_EffectHistoryBudgetEffective(
    const EffectHistoryBudgetRuntimeDesc& budget,
    const EffectEmitterHistoryBudgetRuntimeDesc& usage,
    const EffectHistoryBudgetEffectiveInput& input)
{
    EffectHistoryBudgetEffectiveDesc effective{};
    effective.family = input.family;

    if (budget.preset == EffectHistoryBudgetPreset::Full)
    {
        effective.sourceSampleCount = input.sourceSampleCount;
        effective.renderSegmentCount = input.renderSegmentCount;
        effective.spriteStampCount = input.spriteStampCount;
        return effective;
    }

    const float scale =
        Resolve_EffectHistoryBudgetPresetScale(budget.preset) *
        Resolve_EffectHistoryBudgetFamilyScale(budget, input.family) *
        Resolve_EffectHistoryBudgetBiasScale(usage.densityBias);

    effective.sourceSampleCount = Scale_EffectHistoryBudgetCount(input.sourceSampleCount, scale);
    effective.renderSegmentCount = Scale_EffectHistoryBudgetCount(input.renderSegmentCount, scale);
    effective.spriteStampCount = input.spriteStampCount;
    return effective;
}

enum class EffectSortPolicy : uint8
{
    None,
    EmitterDepth,
};

// Trail이 한 프레임에 기록하는 두 점. 월드 좌표
struct EffectTrailSample
{
    Vec3 baseWorldPosition{}; // 띠 폭의 한쪽 끝
    Vec3 tipWorldPosition{};  // 띠 폭의 반대쪽 끝
    Quat baseWorldRotation{ Quat::Identity };
    Quat tipWorldRotation{ Quat::Identity };
};

// Ribbon, SourceHistorySpriteTrail이 한 프레임에 기록하는 한 점. 월드 좌표
struct EffectSourcePointSample
{
    Vec3 worldPosition{};
    Quat worldRotation{ Quat::Identity };
};

// Trail이 따라갈 두 점을 알려 주는 쪽이 구현한다. 이미터는 무엇에 붙어 있는지 모르고 위치만 받는다
class ENGINE_DLL IEffectTrailSampleProvider
{
public:
    virtual ~IEffectTrailSampleProvider() = default;
    virtual bool Try_GetTrailSample(EffectTrailSample& outSample) const = 0;
};

// Ribbon, SourceHistorySpriteTrail이 따라갈 한 점을 알려 주는 쪽이 구현한다
class ENGINE_DLL IEffectSourcePointSampleProvider
{
public:
    virtual ~IEffectSourcePointSampleProvider() = default;
    virtual bool Try_GetSourcePointSample(EffectSourcePointSample& outSample) const = 0;
};

// 스프라이트나 메시가 어느 쪽을 향할지 정하는 기준
enum class EffectScreenAlignment : uint32
{
    FacingCameraPosition = 0, // 파티클 위치에서 카메라 위치를 바라본다 (기본 billboard)
    Rectangle = 1,            // 카메라 화면의 right, up 축을 그대로 따른다
    Square = 2,               // Rectangle과 같되 가로세로 중 큰 쪽에 맞춰 정사각형으로 만든다
    AwayFromCenter = 3,       // 이미터 중심에서 파티클 쪽으로 뻗는 방향을 기준 방향으로 쓴다
    Velocity = 4,             // 현재 속도 방향을 기준 방향으로 쓴다
    WorldPlaneXY = 5,         // 월드 XY 평면에 고정한다
    WorldPlaneXZ = 6,         // 월드 XZ 평면(바닥)에 고정한다
    WorldUpFacingCamera = 7,  // 세로축을 월드 Y로 세운 채 카메라 쪽으로 돈다
};

// AwayFromCenter, Velocity에서 기준 방향을 어떻게 쓸지 정한다
enum class EffectSpriteDirectionalAlignmentMode : uint32
{
    LookDirection = 0, // 면이 기준 방향을 바라본다
    TextureAxis = 1,   // 카메라를 바라본 채 텍스처의 한 축만 기준 방향에 맞춘다
};

// TextureAxis에서 기준 방향에 맞출 텍스처 축
enum class EffectSpriteTextureAxis : uint32
{
    X = 0, // 가로
    Y = 1, // 세로
};

// 시간에 따라 값을 바꿀 수 있는 머티리얼 숫자 항목
enum class EffectMaterialScalarModulationTarget : uint32
{
    Intensity = 0,
    OpacityPower = 1,
    NoiseStrength = 2,
    AlphaErosion = 3,
    AlphaCutoff = 4,
    CoreIntensity = 5,
    OuterIntensity = 6,
    CoreColor = 7,
    RefractionIntensity = 8,
    MainUVScrollSpeedScale = 9,
    NoiseUVScrollSpeedScale = 10,
    MaskUVScrollSpeedScale = 11,
    FlowUVScrollSpeedScale = 12,
    AlphaMultiplier = 13,
};

// 시간에 따라 값을 바꿀 수 있는 머티리얼 UV 항목
enum class EffectMaterialVec2ModulationTarget : uint32
{
    MainUVOffset = 0,
    NoiseUVOffset = 1,
    MaskUVOffset = 2,
    FlowUVOffset = 3,
};

// 커브 값을 원래 값에 적용하는 방식. 지금은 더하기뿐이다
enum class EffectMaterialVec2ModulationOperation : uint32
{
    Add = 0,
};

// 커브 값을 원래 값에 적용하는 방식. 지금은 곱하기뿐이다
enum class EffectMaterialScalarModulationOperation : uint32
{
    Multiply = 0,
};

// 커브의 가로축으로 쓸 시간
enum class EffectMaterialScalarModulationTimeSource : uint32
{
    ParticleLife = 0,
    EmitterTime = 1,
};

// 머티리얼 숫자 항목 하나를 바꾸는 커브
// key* : 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
struct EffectMaterialScalarModulationCurveDesc
{
    bool enabled{ false };
    uint32 keyCount{ 2 };
    Vec4 keyTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 keyTimesBlock1{};
    Vec4 keyValues{ 1.f, 1.f, 0.f, 0.f };
    Vec4 keyValuesBlock1{};
    Vec4 keyArriveTangents{};
    Vec4 keyArriveTangentsBlock1{};
    Vec4 keyLeaveTangents{};
    Vec4 keyLeaveTangentsBlock1{};
    Vec4 keyModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 keyModesBlock1{};
};

struct EffectMaterialScalarModulatorRuntimeDesc
{
    bool enabled{ true };
    EffectMaterialScalarModulationTarget targetField{ EffectMaterialScalarModulationTarget::Intensity };
    EffectMaterialScalarModulationOperation operation{ EffectMaterialScalarModulationOperation::Multiply };
    EffectMaterialScalarModulationTimeSource timeSource{ EffectMaterialScalarModulationTimeSource::ParticleLife };
    EffectMaterialScalarModulationCurveDesc curve{};
};

// 머티리얼 숫자 항목을 시간에 따라 바꾸는 설정 목록. 앞에서부터 count개만 쓴다
struct EffectMaterialScalarModulationRuntimeDesc
{
    static constexpr uint32 kMaxModulators{ 8 };

    uint32 count{ 0 };
    std::array<EffectMaterialScalarModulatorRuntimeDesc, kMaxModulators> modulators{};
};

// 코어 색(RGB)을 시간에 따라 바꾸는 커브. R, G, B를 따로 담고 키 배치는 위 커브와 같다
struct EffectMaterialCoreColorRgbModulationCurveDesc
{
    bool enabled{ false };
    bool uniformEnabled{ false };        // true면 커브 대신 uniformMin ~ uniformMax에서 뽑은 색을 쓴다
    Vec3 uniformMin{ 1.f, 0.85f, 0.45f };
    Vec3 uniformMax{ 1.f, 0.85f, 0.45f };
    PointParticleRandomSeedRuntimeDesc uniformSeed{};
    uint32 keyCount{ 2 };
    Vec4 keyTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 keyTimesBlock1{};
    Vec4 keyValuesR{ 1.f, 1.f, 0.f, 0.f };
    Vec4 keyValuesRBlock1{};
    Vec4 keyValuesG{ 0.85f, 0.85f, 0.f, 0.f };
    Vec4 keyValuesGBlock1{};
    Vec4 keyValuesB{ 0.45f, 0.45f, 0.f, 0.f };
    Vec4 keyValuesBBlock1{};
    Vec4 keyArriveTangentsR{};
    Vec4 keyArriveTangentsRBlock1{};
    Vec4 keyArriveTangentsG{};
    Vec4 keyArriveTangentsGBlock1{};
    Vec4 keyArriveTangentsB{};
    Vec4 keyArriveTangentsBBlock1{};
    Vec4 keyLeaveTangentsR{};
    Vec4 keyLeaveTangentsRBlock1{};
    Vec4 keyLeaveTangentsG{};
    Vec4 keyLeaveTangentsGBlock1{};
    Vec4 keyLeaveTangentsB{};
    Vec4 keyLeaveTangentsBBlock1{};
    Vec4 keyModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 keyModesBlock1{};
};

struct EffectMaterialCoreColorRgbModulatorRuntimeDesc
{
    bool enabled{ true };
    EffectMaterialScalarModulationTimeSource timeSource{ EffectMaterialScalarModulationTimeSource::EmitterTime };
    EffectMaterialCoreColorRgbModulationCurveDesc curve{};
};

// 코어 색을 시간에 따라 바꾸는 설정 목록. 셰이더가 아니라 CPU에서 계산한다
struct EffectMaterialCoreColorRgbModulationRuntimeDesc
{
    static constexpr uint32 kMaxModulators{ 8 };

    uint32 count{ 0 };
    std::array<EffectMaterialCoreColorRgbModulatorRuntimeDesc, kMaxModulators> modulators{};
};

// 머티리얼 UV 항목 하나를 바꾸는 커브. X, Y를 따로 담고 키 배치는 위 커브와 같다
struct EffectMaterialVec2ModulationCurveDesc
{
    bool enabled{ false };
    uint32 keyCount{ 2 };
    Vec4 keyTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 keyTimesBlock1{};
    Vec4 keyValuesX{ 0.f, 0.f, 0.f, 0.f };
    Vec4 keyValuesXBlock1{};
    Vec4 keyValuesY{ 0.f, 0.f, 0.f, 0.f };
    Vec4 keyValuesYBlock1{};
    Vec4 keyArriveTangentsX{};
    Vec4 keyArriveTangentsXBlock1{};
    Vec4 keyArriveTangentsY{};
    Vec4 keyArriveTangentsYBlock1{};
    Vec4 keyLeaveTangentsX{};
    Vec4 keyLeaveTangentsXBlock1{};
    Vec4 keyLeaveTangentsY{};
    Vec4 keyLeaveTangentsYBlock1{};
    Vec4 keyModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 keyModesBlock1{};
};

struct EffectMaterialVec2ModulatorRuntimeDesc
{
    bool enabled{ true };
    EffectMaterialVec2ModulationTarget targetField{ EffectMaterialVec2ModulationTarget::MainUVOffset };
    EffectMaterialVec2ModulationOperation operation{ EffectMaterialVec2ModulationOperation::Add };
    EffectMaterialScalarModulationTimeSource timeSource{ EffectMaterialScalarModulationTimeSource::EmitterTime };
    EffectMaterialVec2ModulationCurveDesc curve{};
};

// 머티리얼 UV 항목을 시간에 따라 바꾸는 설정 목록. 셰이더가 아니라 CPU에서 계산한다
struct EffectMaterialVec2ModulationRuntimeDesc
{
    static constexpr uint32 kMaxModulators{ 8 };

    uint32 count{ 0 };
    std::array<EffectMaterialVec2ModulatorRuntimeDesc, kMaxModulators> modulators{};
};

// 이미터를 그릴 때 쓰는 머티리얼 값. 텍스처, 블렌드, UV, 왜곡, 유리 효과 값을 한데 담는다
struct EffectRequiredMaterialRuntimeDesc
{
    EffectMaterialFamily materialFamily{
        EffectMaterialFamily::Default }; // 어떤 셰이더와 pass로 그릴지 정하는 분류
    // *TextureGuid, *TexturePath : GUID로 먼저 찾고 못 찾으면 리소스 폴더 기준 경로로 찾는다
    // main 말고는 비워 둘 수 있다
    string mainTextureGuid{};
    string mainTexturePath{};
    string noiseTextureGuid{};
    string noiseTexturePath{};
    string maskTextureGuid{};
    string maskTexturePath{};
    string flowTextureGuid{}; // SpriteDistortion 계열만 쓴다
    string flowTexturePath{};

    EffectMaterialBlendMode blendMode{
        EffectMaterialBlendMode::AlphaBlend };
    string opacitySource{ "Alpha" }; // 불투명도로 쓸 텍스처 채널 이름
    Vec4 tint{ 1.f, 1.f, 1.f, 1.f }; // 텍스처 색에 곱한다
    float intensity{ 1.f };          // 색 밝기 배율
    float opacityPower{ 1.f };       // 불투명도를 거듭제곱해 경계를 날카롭게 한다
    float alphaMultiplier{ 1.f };    // 최종 alpha에 곱한다
    float noiseStrength{ 0.f };      // noise 텍스처가 미치는 정도
    float alphaCutoff{ 0.f };        // alpha가 이보다 낮은 픽셀을 버린다. 지원하는 이미터만 쓴다
    float alphaErosion{ 0.f };       // mask, noise 값으로 alpha를 깎아 내는 정도
    string noiseSource{ "Red" };     // noise로 쓸 텍스처 채널 이름
    string maskSource{ "Alpha" };    // mask로 쓸 텍스처 채널 이름
    bool noiseInvert{ false };       // 값을 1 - x로 뒤집는다
    bool maskInvert{ false };        // 값을 1 - x로 뒤집는다

    // main, noise, mask, flow 텍스처마다 같은 UV 설정을 가진다
    // *UVScale : 반복 배율, *UVOffset : 시작 위치, *UVScrollSpeed : 초당 이동량, *UVRotation : 90도 단위 회전
    Vec2 mainUVScale{ 1.f, 1.f };
    Vec2 mainUVOffset{ 0.f, 0.f };
    Vec2 mainUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode mainUVTilingMode{
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVAxisPolicy mainUVPolicy{
        EffectTextureUVTilingMode::Wrap,
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVRotation mainUVRotation{
        EffectMaterialUVRotation::None };

    Vec2 noiseUVScale{ 1.f, 1.f };
    Vec2 noiseUVOffset{ 0.f, 0.f };
    Vec2 noiseUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode noiseUVTilingMode{
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVAxisPolicy noiseUVPolicy{
        EffectTextureUVTilingMode::Wrap,
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVRotation noiseUVRotation{
        EffectMaterialUVRotation::None };

    Vec2 maskUVScale{ 1.f, 1.f };
    Vec2 maskUVOffset{ 0.f, 0.f };
    Vec2 maskUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode maskUVTilingMode{
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVAxisPolicy maskUVPolicy{
        EffectTextureUVTilingMode::Wrap,
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVRotation maskUVRotation{
        EffectMaterialUVRotation::None };

    Vec2 flowUVScale{ 1.f, 1.f };
    Vec2 flowUVOffset{ 0.f, 0.f };
    Vec2 flowUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode flowUVTilingMode{
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVAxisPolicy flowUVPolicy{
        EffectTextureUVTilingMode::Wrap,
        EffectTextureUVTilingMode::Wrap };
    EffectMaterialUVRotation flowUVRotation{
        EffectMaterialUVRotation::None };

    EffectMaterialAdditiveContributionData additive{}; // Additive 블렌드에서 더하는 양을 정하는 값
    EffectMaterialCoreEmissiveData coreEmissive{};     // alpha에서 밝은 중심과 바깥 후광을 만들어 내는 값
    float refractionIntensity{ 0.f };                  // 왜곡이 화면 UV를 미는 세기
    float refractionPresence{ 1.f };                   // 왜곡 전체에 곱하는 배율
    EffectDistortionShapeMode distortionShapeMode{
        EffectDistortionShapeMode::None };             // 왜곡이 미치는 범위의 모양
    EffectAirSheathMapInterpretation airSheathMapInterpretation{
        EffectAirSheathMapInterpretation::VectorField };
    EffectAirSheathMapScalarSource airSheathMapXSource{
        EffectAirSheathMapScalarSource::Red };
    EffectAirSheathMapScalarSource airSheathMapYSource{
        EffectAirSheathMapScalarSource::Green };
    EffectAirSheathMapVectorSpace airSheathMapVectorSpace{
        EffectAirSheathMapVectorSpace::Screen };
    EffectAirSheathMapComposition airSheathMapComposition{
        EffectAirSheathMapComposition::Replace };
    float airSheathMapInfluence{ 0.f };
    float distortionShapeRadius{ 0.45f };              // 스프라이트 UV 중심에서 잰 반경
    float distortionShapeThickness{ 0.10f };           // Ring은 UV 폭, ShockwaveRing은 화면 픽셀 반폭
    float distortionShapeSoftness{ 0.15f };            // Ring은 UV 감쇠 폭, ShockwaveRing은 화면 픽셀 감쇠 폭
    // glass* : MeshGlass 머티리얼만 쓴다
    float glassAlpha{ 0.18f };                         // 기본 투명도
    float glassAlphaPower{ 1.f };                      // 텍스처 불투명도에 거듭제곱한다
    float glassNormalStrength{ 1.f };                  // 모델 normal을 반영하는 정도
    Color glassRimColor{ 1.f, 1.f, 1.f, 1.f };
    float glassRimIntensity{ 1.5f };
    float glassRimPower{ 3.f };                        // 클수록 테두리 빛이 얇아진다
    Vec3 glassLightDirection{ -0.35f, 0.65f, -0.65f }; // 가짜 조명의 방향. 월드 좌표
    Color glassLightColor{ 1.f, 1.f, 1.f, 1.f };
    float glassLightIntensity{ 1.2f };
    float glassSpecularPower{ 48.f };                  // 클수록 하이라이트가 날카롭다
    float glassSpecularSoftness{ 1.f };                // 하이라이트 폭 보정
    float glassMainInfluence{ 0.25f };                 // main 텍스처의 색과 무늬를 반영하는 정도
    float glassNoiseBreakup{ 0.35f };                  // noise 텍스처로 표면을 흐트러뜨리는 정도
    float glassMaskStrength{ 1.f };
    bool twoSided{ false };                            // 양면으로 그린다. 지원하는 이미터만 쓴다
    uint32 subUVRows{ 1 };                             // flipbook 행 수
    uint32 subUVCols{ 1 };                             // flipbook 열 수
    EffectMaterialCoreColorRgbModulationRuntimeDesc coreColorRgbModulation{};
    EffectMaterialVec2ModulationRuntimeDesc vec2Modulation{};
    EffectMaterialScalarModulationRuntimeDesc scalarModulation{};
};

// 스프라이트가 향하는 방향을 정하는 값
struct EffectSpriteRenderRuntimeDesc
{
    EffectScreenAlignment screenAlignment{ EffectScreenAlignment::FacingCameraPosition };
    EffectSpriteDirectionalAlignmentMode directionalAlignmentMode{ EffectSpriteDirectionalAlignmentMode::TextureAxis };
    EffectSpriteTextureAxis spriteTextureAxis{ EffectSpriteTextureAxis::Y }; // TextureAxis일 때만 쓴다
    float spriteRollOffsetDegrees{ 0.f };                                    // 텍스처가 그려진 방향이 기준과 다를 때 돌려 맞추는 각도
};

// 이미터 재생 시간 설정
struct EffectEmitterPlaybackRuntimeDesc
{
    float duration{ 1.f };            // 루프 한 번의 길이(초)
    uint32 loopCount{ 0 };            // 0이면 무한 반복
    float delay{ 0.f };               // 루프를 시작하기 전에 기다리는 시간(초)
    bool delayFirstLoopOnly{ false }; // true면 첫 루프에만 delay를 적용한다
    bool killOnDeactivate{ false };   // 아직 읽는 곳이 없다
    bool killOnCompleted{ false };    // 마지막 루프가 끝나면 남은 파티클을 바로 지운다
};

// 한 번에 그리는 개수 제한
struct EffectDrawLimitRuntimeDesc
{
    bool useMaxDrawCount{ true };
    uint32 maxDrawCount{ 500 }; // 동시에 그리는 파티클 수 상한. 버퍼 크기는 바꾸지 않는다
};

// 반투명 이미터끼리의 그리기 순서 설정
struct EffectRequiredSortRuntimeDesc
{
    EffectSortPolicy sortPolicy{ EffectSortPolicy::None };
    int32 sortLayer{ 0 };        // 낮은 layer를 먼저 그린다
    float artistSortBias{ 0.f }; // 양수면 더 앞에, 음수면 더 뒤에 있는 것처럼 순서를 보정한다
};

// Required 모듈의 값을 용도별로 묶은 것
struct EffectRequiredRuntimeDesc
{
    EffectRequiredMaterialRuntimeDesc material{};
    EffectSpriteRenderRuntimeDesc spriteRender{};
    EffectEmitterPlaybackRuntimeDesc playback{};
    EffectDrawLimitRuntimeDesc drawLimit{};
    EffectRequiredSortRuntimeDesc sort{};
};

// Spawn 모듈의 값
struct EffectSpawnRuntimeDesc
{
    uint32 instanceCount{ 96 };             // 만들어 둘 파티클 수
    Vec3 spawnRange{ 1.f, 1.f, 1.f };       // 스폰 위치를 흩뜨리는 상자 범위
    PointParticleSpawnDesc particleSpawn{}; // 연속 생성과 버스트 생성 규칙
};

// Lifetime 모듈의 값
struct EffectLifetimeRuntimeDesc
{
    Vec2 lifeTime{ 0.5f, 1.f };                         // 수명 범위(초). x가 최소, y가 최대
    PointParticleFloatCurveRuntimeDesc lifeTimeCurve{}; // 수명을 커브로 정할 때 쓴다
};

// InitialSize 모듈의 값
struct EffectInitialSizeRuntimeDesc
{
    bool enabled{ false };        // false면 모듈이 없는 것으로 본다
    Vec2 sizeMin{ 0.12f, 0.12f }; // 가로, 세로 크기 하한
    Vec2 sizeMax{ 0.28f, 0.28f }; // 가로, 세로 크기 상한
    PointParticleRandomSeedRuntimeDesc sizeSeed{};
};

// InitialColor 모듈의 값
struct EffectInitialColorRuntimeDesc
{
    Vec4 startColorMin{ 1.f, 1.f, 1.f, 1.f };
    Vec4 startColorMax{ 1.f, 1.f, 1.f, 1.f };
    PointParticleRandomSeedRuntimeDesc colorSeed{};
    PointParticleRandomSeedRuntimeDesc alphaSeed{};
};

// ColorOverLife 모듈의 값
struct EffectColorOverLifeRuntimeDesc
{
    Vec4 endColorMin{ 1.f, 1.f, 1.f, 1.f };
    Vec4 endColorMax{ 1.f, 1.f, 1.f, 1.f };
    PointParticleColorOverLifeCurveDesc curve{}; // 끝 색을 커브로 정할 때 쓴다
    PointParticleRandomSeedRuntimeDesc colorSeed{};
    PointParticleRandomSeedRuntimeDesc alphaSeed{};
};

// Trail 전용 SpawnPerUnit 모듈의 값. 빠르게 움직일 때 이동 거리에 맞춰 샘플을 더 끼워 넣는다
struct EffectTrailSpawnPerUnitRuntimeDesc
{
    bool enabled{ false };
    float spawnPerUnit{ 0.f };      // 단위 거리마다 끼워 넣을 샘플 수
    float unitScalar{ 1.f };        // 단위 거리 하나의 월드 길이
    float movementTolerance{ 0.f }; // 이보다 적게 움직이면 샘플을 만들지 않는다
    float maxFrameDistance{ 0.f };  // 한 프레임에 이보다 많이 움직이면 기록을 새로 시작한다. 0 이하면 제한 없음
};

// ComputeSpriteEmitter를 만들 때 넘기는 값. 모듈마다 정리된 값을 그대로 담는다
struct ComputeSpriteEmitterDesc : public GameObject::GAMEOBJECT_DESC
{
    PointParticleDrawMode drawMode{
        PointParticleDrawMode::DrawIndexedInstancedIndirect };
    EffectEmitterRenderLayerOverride renderLayerOverride{
        EffectEmitterRenderLayerOverride::Auto }; // Auto면 머티리얼과 이미터 종류에 따라 render group을 고른다
    EffectRequiredRuntimeDesc required{};
    EffectSpawnRuntimeDesc spawn{};
    EffectLifetimeRuntimeDesc lifetime{};
    EffectInitialSizeRuntimeDesc initialSize{};
    EffectInitialColorRuntimeDesc initialColor{};
    EffectColorOverLifeRuntimeDesc colorOverLife{};
    PointParticleSubUVFrameOverLifeDesc subUVFrameOverLife{};
    PointParticleSizeByLifeDesc sizeByLife{};
    PointParticleMotionDesc motion{};             // 속도, 가속 같은 이동 모듈을 합친 값
    EffectOrbitOverLifeRuntimeDesc orbitOverLife{};
    PointParticleRotationDesc rotation{};
    PointParticleSpriteTiltDesc spriteTilt{};
    PointParticleRandomSeedRuntimeDesc lifetimeSeed{};
    PointParticleInitialLocationDesc initialLocation{};
    PointParticleSphereLocationDesc sphereLocation{};
    PointParticlePlaneRadialLocationDesc planeRadialLocation{};
    PointParticleCylinderLocationDesc cylinderLocation{};
    PointParticlePlaneRadialOrientationDesc planeRadialOrientation{};
    PointParticleCylinderOrientationDesc cylinderOrientation{};
    PointParticleRandomSeedRuntimeDesc initialLocationSeed{};
    PointParticleRandomSeedRuntimeDesc sphereLocationSeed{};
    PointParticleRandomSeedRuntimeDesc subUVRandomFrameSeed{};
    Vec3 center{ 0.f, 0.f, 0.f };                 // 스폰 중심. 이펙트 루트에 붙으면 루트 위치로 덮어쓴다
};

// ComputeTrailEmitter를 만들 때 넘기는 값
struct ComputeTrailEmitterDesc : public GameObject::GAMEOBJECT_DESC
{
    EffectEmitterRenderLayerOverride renderLayerOverride{
        EffectEmitterRenderLayerOverride::Auto }; // Auto면 머티리얼에 따라 render group을 고른다
    EffectRequiredMaterialRuntimeDesc material{};
    EffectEmitterPlaybackRuntimeDesc playback{};
    EffectLifetimeRuntimeDesc lifetime{};
    PointParticleRandomSeedRuntimeDesc lifetimeSeed{};
    bool useLifetimeSegmentLifetime{ false };     // true면 segmentLifetime 대신 Lifetime 모듈의 수명을 쓴다
    EffectInitialColorRuntimeDesc initialColor{};
    EffectColorOverLifeRuntimeDesc colorOverLife{};
    PointParticleSizeByLifeDesc sizeByLife{};     // 띠 폭 배율로 쓴다
    EffectTrailSpawnPerUnitRuntimeDesc spawnPerUnit{};

    float width{ 1.f };             // 두 점 사이 폭에 곱하는 비율. 1이면 원래 폭
    float segmentLifetime{ 0.25f }; // 샘플 하나가 화면에 남는 시간(초)
    uint32 historyCount{ 32 };      // 보관할 샘플 수 상한
    float uvTiling{ 1.f };          // 진행 방향으로 텍스처를 반복하는 횟수
    float maxTrailLength{ 0.f };    // 머리에서부터 보이는 최대 길이. 0 이하면 제한 없음
    float tailFadeLength{ 0.1f };   // maxTrailLength 끝에서 alpha를 줄여 가는 거리
    bool autoLifeFade{ true };      // 샘플이 오래될수록 alpha를 줄인다
    float sampleSpacing{ 0.08f };   // 그릴 때 곡선을 나누는 거리 간격
    uint32 curveSubdivision{ 4 };   // 기록된 샘플 사이를 최대 몇 조각으로 나눌지
    bool smoothTangent{ true };     // 곡선을 나누기 전에 꺾인 곳을 완만하게 다듬는다
    float sideFade{ 0.08f };        // 폭 가장자리에서 alpha를 줄이는 정도

    Weak<IEffectTrailSampleProvider> sampleProvider{}; // 두 점을 알려 주는 쪽. 이미터가 소유하지 않는다
};

enum class EffectRibbonRenderAxis : uint8
{
    CameraUp,
    ViewUp,
    WorldUp,
    SourceUp,
    SourceRight,
};

// Ribbon의 폭이 펼쳐지는 방향의 기준축
enum class EffectRibbonSpreadBasis : uint8
{
    CameraFacing,
    ViewUp,
    WorldUp,
    SourceUp,
    SourceRight,
};

// Beam의 끝점을 정하는 방식
enum class EffectBeamEndpointMode : uint8
{
    StartEnd,        // localStart와 localEnd를 잇는다
    DirectionLength, // localStart에서 localDirection 방향으로 length만큼 뻗는다
};

// Beam의 가지가 뻗는 모양
enum class EffectBeamBranchPreset : uint8
{
    EndGuided,  // 벌어졌다가 Beam 끝점 둘레로 모인다
    DownStrike, // 지정한 아래쪽 축으로 뻗는다
    Entangle,   // 본줄기 둘레를 감는다
    ShortCrack, // 시작점 둘레로 짧게 갈라진다
};

// BeamEnvelopeOverLife 모듈의 값. 수명에 따라 Beam이 보이는 구간과 폭 배율을 바꾼다
struct EffectBeamEnvelopeOverLifeRuntimeDesc
{
    bool enabled{ false };
    float startRatioFallback{ 0.f };
    float endRatioFallback{ 1.f };
    float widthScaleFallback{ 1.f };
    PointParticleFloatCurveRuntimeDesc startRatioOverLife{};
    PointParticleFloatCurveRuntimeDesc endRatioOverLife{};
    PointParticleFloatCurveRuntimeDesc widthScaleOverLife{};
};

// ComputeGeneratedBeamEmitter를 만들 때 넘기는 값
struct ComputeBeamEmitterDesc : public GameObject::GAMEOBJECT_DESC
{
    EffectEmitterRenderLayerOverride renderLayerOverride{
        EffectEmitterRenderLayerOverride::Auto }; // Auto면 머티리얼에 따라 render group을 고른다
    EffectRequiredMaterialRuntimeDesc material{};
    EffectEmitterPlaybackRuntimeDesc playback{};
    EffectLifetimeRuntimeDesc lifetime{};
    PointParticleRandomSeedRuntimeDesc lifetimeSeed{};
    bool useLifetimeVisualLife{ false };          // true면 Lifetime 모듈의 수명을 Beam이 보이는 시간으로 쓴다
    EffectRequiredSortRuntimeDesc sort{};
    EffectInitialColorRuntimeDesc initialColor{};
    EffectColorOverLifeRuntimeDesc colorOverLife{};
    PointParticleSubUVFrameOverLifeDesc subUVFrameOverLife{};
    PointParticleSizeByLifeDesc sizeByLife{};     // 폭 배율로 쓴다
    EffectBeamEnvelopeOverLifeRuntimeDesc beamEnvelopeOverLife{};
    PointParticleRandomSeedRuntimeDesc subUVRandomFrameSeed{};
    bool usePerStripSubUVVariation{ false };      // true면 줄기마다 다른 SubUV 프레임을 고른다. 옛 에셋과 맞추려고 남겨 둔 값이다

    EffectBeamEndpointMode endpointMode{
        EffectBeamEndpointMode::StartEnd };
    Vec3 localStart{ 0.f, 2.f, 0.f };       // 시작점. 이미터 로컬 좌표
    Vec3 localEnd{ 0.f, -2.f, 0.f };        // StartEnd에서 쓰는 끝점
    Vec3 localDirection{ 0.f, -1.f, 0.f };  // DirectionLength에서 쓰는 방향
    float length{ 4.f };                    // DirectionLength에서 쓰는 길이
    uint32 segmentCount{ 8 };               // 줄기 하나를 나누는 조각 수
    float noiseAmplitude{ 0.f };            // 중심선에서 흔들리는 크기
    uint32 seed{ 1 };                       // 흔들리는 모양을 정하는 seed
    uint32 stripCount{ 1 };                 // 같은 시작점에서 뻗는 줄기 수
    float endSpreadRadius{ 0.f };           // 줄기 끝이 끝점 둘레로 퍼지는 반경
    float lengthVariance{ 0.f };            // 줄기마다 길이가 달라지는 정도
    EffectBeamBranchPreset branchPreset{
        EffectBeamBranchPreset::EndGuided };
    bool branchEnabled{ false };
    uint32 branchCount{ 0 };                // 줄기 하나에 붙는 가지 수 상한
    float branchChance{ 1.f };              // 가지 후보가 실제로 생길 확률
    uint32 branchSegmentCount{ 3 };         // 가지 하나를 나누는 조각 수
    float branchLength{ 0.75f };
    float branchLengthVariance{ 0.25f };
    float branchStartMin{ 0.2f };           // 본줄기의 어느 비율 구간에서 가지가 시작할지 (Min ~ Max)
    float branchStartMax{ 0.85f };
    float branchSpreadRadius{ 0.5f };
    float branchEndSpreadRadius{ 0.5f };    // EndGuided: 가지 끝이 Beam 끝점 둘레로 퍼지는 반경
    float branchOutwardAmount{ 0.25f };     // EndGuided: 시작 직후 본줄기에서 벌어지는 정도
    float branchCurveAmount{ 0.5f };        // EndGuided: 끝점으로 휘어 모이는 정도
    float branchDownLength{ 1.f };          // DownStrike: 아래로 뻗는 길이
    float branchEntangleRadius{ 0.35f };    // Entangle: 본줄기를 감는 반경
    float branchEntangleAdvance{ 0.25f };   // Entangle: 본줄기를 따라 나아가는 비율
    float branchCrackLength{ 0.5f };        // ShortCrack: 뻗는 길이
    float branchCrackSpreadRadius{ 0.25f }; // ShortCrack: 끝이 퍼지는 반경
    float branchWidthScale{ 0.45f };        // 본줄기 폭에 대한 가지 폭 비율
    uint32 branchSeedOffset{ 1009 };        // seed에 섞어 가지 모양을 본줄기와 다르게 만든다
    float baseWidth{ 0.25f };               // SizeByLife를 곱하기 전 폭
    float tilingDistance{ 0.f };            // 0 이하면 보이는 길이에 텍스처를 늘이고, 양수면 이 거리마다 반복한다
};

// Ribbon, SourceHistorySpriteTrail이 지나간 자리를 어디에서 기록할지
enum class EffectSourceHistorySourceMode : uint8
{
    SelfRoot,        // 이미터 자신의 위치
    ParticleEmitter, // 같은 이펙트 안 다른 이미터의 파티클 위치
};

// ParticleEmitter 방식에서 따라갈 파티클 하나의 위치
struct EffectFollowerSourcePoint
{
    uint32 sourceIndex{}; // 파티클을 구분하는 번호
    Vec3 position{};      // 이번 프레임의 월드 위치
};

// ComputeSourceHistoryRibbonEmitter를 만들 때 넘기는 값
struct ComputeSourceHistoryRibbonEmitterDesc : public GameObject::GAMEOBJECT_DESC
{
    EffectEmitterRenderLayerOverride renderLayerOverride{
        EffectEmitterRenderLayerOverride::Auto };  // Auto면 머티리얼에 따라 render group을 고른다
    EffectRequiredMaterialRuntimeDesc material{};
    EffectEmitterPlaybackRuntimeDesc playback{};
    EffectLifetimeRuntimeDesc lifetime{};
    PointParticleRandomSeedRuntimeDesc lifetimeSeed{};
    bool useLifetimeSampleLifetime{ false };       // true면 sampleLifetime 대신 Lifetime 모듈의 수명을 쓴다
    EffectRequiredSortRuntimeDesc sort{};
    EffectInitialColorRuntimeDesc initialColor{};
    EffectColorOverLifeRuntimeDesc colorOverLife{};
    PointParticleSubUVFrameOverLifeDesc subUVFrameOverLife{};
    PointParticleSizeByLifeDesc sizeByLife{};      // 띠 폭 배율로 쓴다
    PointParticleInitialLocationDesc headOffset{}; // InitialLocation 모듈의 값. 기록할 위치를 옮기는 offset으로 쓴다
    PointParticleRandomSeedRuntimeDesc headOffsetSeed{};
    PointParticleRandomSeedRuntimeDesc subUVRandomFrameSeed{};

    EffectSourceHistorySourceMode sourceMode{
        EffectSourceHistorySourceMode::SelfRoot };

    uint32 sourceEmitterId{};      // ParticleEmitter 방식에서 따라갈 이미터의 id
    uint32 followerLaneCount{ 1 }; // ParticleEmitter 방식에서 동시에 따라갈 파티클 수 상한
    uint32 maxSampleCount{ 64 };   // 보관할 샘플 수 상한
    float sampleSpacing{ 0.08f };  // 이 거리 이상 움직이면 샘플을 추가한다
    uint32 curveSubdivision{ 4 };  // 기록된 샘플 사이를 최대 몇 조각으로 나눌지
    bool smoothTangent{ true };    // 곡선을 나누기 전에 꺾인 곳을 완만하게 다듬는다
    float sampleInterval{ 0.f };   // 0보다 크면 멈춰 있어도 이 시간마다 샘플을 추가한다
    float sampleLifetime{ 0.35f }; // 샘플 하나가 남아 있는 시간(초). 빨리 움직일수록 꼬리가 길어진다

    float maxLength{ 0.f };      // 머리에서부터 보이는 최대 길이. 0 이하면 제한 없음
    float tailFadeLength{ 0.f }; // maxLength 끝에서 alpha를 줄여 가는 거리

    bool laneSpawnFadeInEnabled{ true };    // 새로 따라가기 시작한 파티클의 띠 폭을 0에서부터 키운다
    float laneSpawnFadeInDuration{ 0.08f }; // 폭이 다 커지는 데 걸리는 시간(초)

    float baseWidth{ 0.3f };                     // SizeByLife를 곱하기 전 폭
    float tilingDistance{ 0.f };                 // 0 이하면 보이는 길이에 텍스처를 늘이고, 양수면 이 거리마다 반복한다
    bool autoLifeFade{ false };                  // 샘플이 오래될수록 alpha를 줄인다
    bool tailCollapseOnIdle{ true };             // 대상이 느려지거나 멈추면 꼬리를 머리 쪽으로 당긴다
    float tailCollapseSpeed{ 10.f };             // 꼬리를 당기는 속도
    EffectRibbonSpreadBasis spreadBasis{
        EffectRibbonSpreadBasis::CameraFacing }; // 폭이 펼쳐지는 방향의 기준축
    float spreadAngleDegrees{ 0.f };             // 기준축에서 진행 방향을 축으로 더 돌리는 각도
    bool useManualRoll{ false };                 // true면 manualRollDegrees만큼 더 돌린다
    float manualRollDegrees{ 0.f };
};

// 스탬프를 새로 찍는 기준
enum class EffectSourceHistorySpriteTrailStampSpawnMode : uint8
{
    Distance, // stampSpacing만큼 움직일 때마다
    Time,     // stampInterval초마다
};

enum class EffectSourceHistorySpriteTrailPathFollowDirection : uint8
{
    TowardHead,
    TowardTail,
};

enum class EffectSourceHistorySpriteTrailPathReplayMode : uint8
{
    RecordedSpeed,
    FitDuration,
};

enum class EffectSourceHistorySpriteTrailPathReplayStartMode : uint8
{
    TailFirst,
    AllAtOnce,
};

// 스탬프가 경로 끝에 닿았을 때의 처리
enum class EffectSourceHistorySpriteTrailArrivalMode : uint8
{
    KillOnArrive,
    ClampAtEnd,
};

// 찍힌 스탬프가 기록된 경로를 따라 움직이게 하는 값
struct EffectSourceHistorySpriteTrailPathFollowRuntimeDesc
{
    bool enabled{ false };       // true면 스탬프 위치를 속도가 아니라 경로 위 거리로 정한다
    EffectSourceHistorySpriteTrailPathFollowDirection direction{ EffectSourceHistorySpriteTrailPathFollowDirection::TowardHead };
    Vec2 speed{ 1.f, 1.f };      // 초당 나아가는 경로 거리 범위
    PointParticleRandomSeedRuntimeDesc speedSeed{};
    Vec2 startDelay{ 0.f, 0.f }; // 움직이기 전에 기다리는 시간 범위(초)
    PointParticleRandomSeedRuntimeDesc startDelaySeed{};
    EffectSourceHistorySpriteTrailArrivalMode arrivalMode{ EffectSourceHistorySpriteTrailArrivalMode::KillOnArrive };
};

// 기록된 경로를 다시 재생해 스탬프를 움직이는 값
struct EffectSourceHistorySpriteTrailPathReplayRuntimeDesc
{
    bool enabled{ false }; // true면 스탬프 위치를 경로 재생 결과로 정한다
    float delayTime{ 0.f };
    EffectSourceHistorySpriteTrailPathReplayMode replayMode{ EffectSourceHistorySpriteTrailPathReplayMode::RecordedSpeed };
    float speedScale{ 1.f };
    float drainDuration{ 0.35f };
    PointParticleFloatCurveRuntimeDesc drainCurve{};
    EffectSourceHistorySpriteTrailPathReplayStartMode startMode{ EffectSourceHistorySpriteTrailPathReplayStartMode::TailFirst };
    EffectSourceHistorySpriteTrailArrivalMode arrivalMode{ EffectSourceHistorySpriteTrailArrivalMode::KillOnArrive };
};

// ComputeSourceHistorySpriteTrailEmitter를 만들 때 넘기는 값
struct ComputeSourceHistorySpriteTrailEmitterDesc : public GameObject::GAMEOBJECT_DESC
{
    EffectEmitterRenderLayerOverride renderLayerOverride{ EffectEmitterRenderLayerOverride::Auto };
    EffectRequiredMaterialRuntimeDesc material{};
    EffectEmitterPlaybackRuntimeDesc playback{};
    EffectDrawLimitRuntimeDesc drawLimit{};
    EffectLifetimeRuntimeDesc lifetime{};
    PointParticleRandomSeedRuntimeDesc lifetimeSeed{};
    bool useLifetimeStampLifetime{ false };
    EffectRequiredSortRuntimeDesc sort{};
    EffectInitialSizeRuntimeDesc initialSize{};
    EffectInitialColorRuntimeDesc initialColor{};
    EffectColorOverLifeRuntimeDesc colorOverLife{};
    PointParticleSubUVFrameOverLifeDesc subUVFrameOverLife{};
    PointParticleSizeByLifeDesc sizeByLife{};
    PointParticleMotionDesc motion{};
    PointParticleRotationDesc rotation{};
    PointParticleSpriteTiltDesc spriteTilt{};
    PointParticleRandomSeedRuntimeDesc subUVRandomFrameSeed{};
    EffectSpriteRenderRuntimeDesc spriteRender{};

    EffectSourceHistorySourceMode sourceMode{ EffectSourceHistorySourceMode::SelfRoot };
    uint32 sourceEmitterId{};
    uint32 followerLaneCount{ 1 };
    float sampleLifetime{ 0.35f };
    float sampleSpacing{ 0.08f };
    uint32 curveSubdivision{ 4 }; // 기록된 샘플 사이를 최대 몇 조각으로 나눌지
    bool smoothTangent{ true };   // 곡선을 나누기 전에 꺾인 곳을 완만하게 다듬는다
    float maxLength{ 0.f };

    EffectSourceHistorySpriteTrailStampSpawnMode stampSpawnMode{ EffectSourceHistorySpriteTrailStampSpawnMode::Distance };
    float stampSpacing{ 0.12f };
    float stampInterval{ 0.03f };
    float stampLifetime{ 0.18f };
    uint32 maxStampCount{ 128 };
    float cardLength{ 0.45f };
    float cardWidth{ 0.08f };
    bool flipU{ false };
    bool flipV{ false };
    float rotationOffsetDegrees{ 0.f };
    float spawnJitter{ 0.f };
    EffectSourceHistorySpriteTrailPathFollowRuntimeDesc pathFollow{};
    EffectSourceHistorySpriteTrailPathReplayRuntimeDesc pathReplay{};

    Weak<IEffectSourcePointSampleProvider> sourcePointSampleProvider{}; // 따라갈 점을 알려 주는 쪽. 이미터가 소유하지 않는다
};

// MeshEmitter가 수명에 따라 Vec3 값을 바꿀 때 쓰는 커브. CPU에서 계산한다
// curveKey* : 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
struct MeshVector3CurveRuntimeDesc
{
    bool enabled{ false };                    // true면 수명 진행률로 커브를 계산한다
    Vec3 start{ 1.f, 1.f, 1.f };              // 커브를 쓰지 않을 때의 시작값
    Vec3 end{ 1.f, 1.f, 1.f };                // 커브를 쓰지 않을 때의 끝값
    uint32 curveKeyCount{ 2 };
    Vec4 curveKeyTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyTimesBlock1{};
    Vec4 curveKeyValuesX{ 1.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyValuesXBlock1{};
    Vec4 curveKeyValuesY{ 1.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyValuesYBlock1{};
    Vec4 curveKeyValuesZ{ 1.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyValuesZBlock1{};
    Vec4 curveKeyArriveTangentsX{};
    Vec4 curveKeyArriveTangentsXBlock1{};
    Vec4 curveKeyLeaveTangentsX{};
    Vec4 curveKeyLeaveTangentsXBlock1{};
    Vec4 curveKeyArriveTangentsY{};
    Vec4 curveKeyArriveTangentsYBlock1{};
    Vec4 curveKeyLeaveTangentsY{};
    Vec4 curveKeyLeaveTangentsYBlock1{};
    Vec4 curveKeyArriveTangentsZ{};
    Vec4 curveKeyArriveTangentsZBlock1{};
    Vec4 curveKeyLeaveTangentsZ{};
    Vec4 curveKeyLeaveTangentsZBlock1{};
    Vec4 curveKeyModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 curveKeyModesBlock1{};
};

// MeshEmitter의 크기와 회전 값
struct EffectMeshTransformRuntimeDesc
{
    EffectScreenAlignment alignment{ EffectScreenAlignment::FacingCameraPosition }; // 메시가 기본으로 향하는 방향의 기준

    bool initialScaleEnabled{ false };         // InitialMeshSize 모듈이 있는지
    Vec3 initialScaleMin{ 0.12f, 0.12f, 0.12f };
    Vec3 initialScaleMax{ 0.28f, 0.28f, 0.28f };
    PointParticleRandomSeedRuntimeDesc initialScaleSeed{};
    MeshVector3CurveRuntimeDesc scaleByLife{}; // MeshSizeByLife 모듈. 크기에 곱한다

    bool rotationEnabled{ false };
    Vec3 initialRotationDegreesMin{ 0.f, 0.f, 0.f };          // 스폰할 때의 회전 범위. 오일러 각(도)
    Vec3 initialRotationDegreesMax{ 0.f, 0.f, 0.f };
    PointParticleRandomSeedRuntimeDesc initialRotationSeed{};
    MeshVector3CurveRuntimeDesc rotationByLife{};             // 수명에 따라 더하는 회전. 오일러 각(도)
    Vec3 initialAngularVelocityDegreesMin{ 0.f, 0.f, 0.f };   // 초당 회전 속도 범위. 오일러 각(도)
    Vec3 initialAngularVelocityDegreesMax{ 0.f, 0.f, 0.f };
    bool initialAngularVelocityInWorldSpace{ false };         // true면 회전 축을 월드 기준으로 본다
    PointParticleRandomSeedRuntimeDesc initialAngularVelocitySeed{};
    MeshVector3CurveRuntimeDesc angularVelocityScaleByLife{}; // 회전 속도에 곱하는 배율
};

enum class EffectMeshDirectionAlignTargetMode : uint8
{
    Direction,
    Point,
};

enum class EffectMeshDirectionAlignSpace : uint8
{
    Local,
    World,
};

enum class EffectMeshDirectionAlignBlendMode : uint8
{
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut,
};

// MeshDirectionAlignOverLife 모듈의 값. 수명에 따라 메시를 목표 방향으로 돌려 맞춘다
struct MeshDirectionAlignRuntimeDesc
{
    bool enabled{ false };
    EffectMeshDirectionAlignTargetMode targetMode{ EffectMeshDirectionAlignTargetMode::Direction };
    EffectMeshDirectionAlignSpace space{ EffectMeshDirectionAlignSpace::World };
    Vec3 target{ 0.f, 0.f, 1.f };                             // Direction이면 방향, Point면 위치
    PointParticlePlaneRadialOrientationAxis meshForwardAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveZ }; // 목표 방향에 맞출 메시의 축
    PointParticlePlaneRadialOrientationAxis meshUpAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveY }; // 위쪽으로 삼을 메시의 축
    PointParticleFloatCurveRuntimeDesc alignmentProgress{};   // 수명 진행률에 따른 정렬 정도(0 ~ 1)
    Vec2 randomDelay{ 0.f, 0.f };                             // 정렬을 늦추는 정도의 범위. 수명 진행률 단위
    PointParticleRandomSeedRuntimeDesc randomDelaySeed{};
    Vec2 randomWeightScale{ 1.f, 1.f };                       // 정렬 정도에 곱하는 배율 범위
    PointParticleRandomSeedRuntimeDesc randomWeightScaleSeed{};
    EffectMeshDirectionAlignBlendMode blendMode{ EffectMeshDirectionAlignBlendMode::Linear };
};

// MeshEmitter를 만들 때 넘기는 값
struct MeshEmitterDesc : public GameObject::GAMEOBJECT_DESC
{
    EffectEmitterRenderLayerOverride renderLayerOverride{
        EffectEmitterRenderLayerOverride::Auto }; // Auto면 머티리얼과 블렌드 방식에 따라 render group을 고른다
    string modelGuid{};                           // GUID로 먼저 찾고 못 찾으면 modelPath로 찾는다
    string modelPath{};                           // 에셋 루트 기준 경로
    Vec3 previewScale{ 1.f, 1.f, 1.f };           // 메시 크기 전체에 곱한다
    bool useModelMaterials{ false };              // true면 모델에 지정된 머티리얼을 먼저 쓴다
    EffectRequiredMaterialRuntimeDesc material{};
    EffectEmitterPlaybackRuntimeDesc playback{};
    EffectDrawLimitRuntimeDesc drawLimit{};
    EffectRequiredSortRuntimeDesc sort{};
    EffectSpawnRuntimeDesc spawn{};
    EffectLifetimeRuntimeDesc lifetime{};
    PointParticleRandomSeedRuntimeDesc lifetimeSeed{};
    EffectInitialColorRuntimeDesc initialColor{};
    EffectColorOverLifeRuntimeDesc colorOverLife{};
    PointParticleMotionDesc motion{};
    EffectOrbitOverLifeRuntimeDesc orbitOverLife{};
    PointParticleInitialLocationDesc initialLocation{};
    PointParticleRandomSeedRuntimeDesc initialLocationSeed{};
    PointParticleSphereLocationDesc sphereLocation{};
    PointParticleRandomSeedRuntimeDesc sphereLocationSeed{};
    PointParticlePlaneRadialLocationDesc planeRadialLocation{};
    PointParticleCylinderLocationDesc cylinderLocation{};
    PointParticleSphereRadialOrientationDesc sphereRadialOrientation{};
    PointParticlePlaneRadialOrientationDesc planeRadialOrientation{};
    PointParticleCylinderOrientationDesc cylinderOrientation{};
    EffectMeshTransformRuntimeDesc meshTransform{};
    MeshDirectionAlignRuntimeDesc meshDirectionAlign{};
};

using EffectEmitterConcreteDesc = variant<
    ComputeSpriteEmitterDesc,
    ComputeTrailEmitterDesc,
    ComputeSourceHistoryRibbonEmitterDesc,
    ComputeSourceHistorySpriteTrailEmitterDesc,
    ComputeBeamEmitterDesc,
    MeshEmitterDesc>;

// 이미터 하나의 정의
struct EffectEmitterDefinition
{
    uint32 id{};
    string name{};
    EffectEmitterKind kind{ EffectEmitterKind::Sprite };
    bool enabled{ true };                                      // false면 이미터를 만들지 않는다
    EffectEmitterHistoryBudgetRuntimeDesc historyBudget{};
    EffectHistoryBudgetEffectiveDesc effectiveHistoryBudget{}; // 품질 설정을 적용해 계산해 둔 개수

    Vec3 localPosition{ 0.f, 0.f, 0.f };          // 이펙트 루트 기준 위치
    Vec3 localRotationDegrees{ 0.f, 0.f, 0.f };   // 이펙트 루트 기준 회전. 오일러 각(도)
    bool useLocalSpace{ false };                  // true면 파티클이 루트를 따라 움직인다
    EffectEmitterRenderLayerOverride renderLayerOverride{
        EffectEmitterRenderLayerOverride::Auto }; // Auto면 이미터가 정한 render group을 따른다

    EffectEmitterConcreteDesc concreteDesc{
        ComputeSpriteEmitterDesc{} };
};

// 이펙트 하나의 정의. 에셋에서 읽어 여러 EffectInstance가 함께 쓴다
struct EffectDefinition
{
    string name{};
    EffectHistoryBudgetRuntimeDesc historyBudget{}; // 기본값 Full은 샘플 수를 줄이지 않는다
    vector<EffectHistorySourceGroupBudgetDesc> historySourceGroups{};
    vector<EffectEmitterDefinition> emitters{};
};

// EffectInstance를 만들 때 넘기는 값
struct EffectInstanceDesc : public GameObject::GAMEOBJECT_DESC
{
    Shared<const EffectDefinition> definition{};
};

NS_END
