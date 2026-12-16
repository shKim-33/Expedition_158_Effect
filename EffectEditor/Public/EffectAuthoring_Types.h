#pragma once
#include <variant>
#include "EffectMaterialAuthoring_Types.h"
#include "EffectRuntime_Types.h"
#include "Particle_Types.h"

NS_BEGIN(EffectEditor)

// 이펙트 에디터에서 편집하고 JSON으로 저장하는 이펙트 데이터 타입들
// enum 멤버 이름은 JSON에 문자열 그대로 저장되므로 바꾸면 기존 파일을 읽지 못한다
// field 이름은 EffectAuthoringJsonSerializer.cpp의 JSON 키와 같게 맞춰 둔다

// 이미터에 붙는 모듈 종류. 값마다 AuthoringModuleData의 데이터 타입 하나가 대응한다
enum class AuthoringModuleType : uint8
{
    Required,
    Spawn,
    Lifetime,
    InitialLocation,
    SphereLocation,
    PlaneRadialLocation,
    CylinderLocation,
    InitialSize,
    InitialMeshSize,
    InitialVelocity,
    InitialRadialVelocity,
    VelocityCone,
    SourceMotionVelocity,
    Acceleration,
    Drag,
    VelocityOverLife,
    OrbitOverLife,
    InitialRotation,
    SphereRadialOrientation,
    PlaneRadialOrientation,
    CylinderOrientation,
    RotationOverLife,
    SpriteTilt,
    SpriteTiltOverLife,
    InitialRotationRate,
    RotationRateScaleByLife,
    InitialMeshRotation,
    MeshRotationOverLife,
    MeshDirectionAlignOverLife,
    InitialMeshRotationRate,
    MeshRotationRateScaleByLife,
    InitialColor,
    ColorOverLife,
    SubUVFrameOverLife,
    SizeByLife,
    BeamEnvelopeOverLife,
    MeshSizeByLife,
    SpawnPerUnit,
    SourceHistorySpriteTrailPathFollow,
    SourceHistorySpriteTrailPathReplay,
    RibbonOrientation,
    MaterialScalarModulation,
};

enum class EffectAuthoringSelectionKind : uint8
{
    None,
    Emitter,
    TypeData,
    Module,
};

enum class EmitterRenderLayerOverride : uint8
{
    Auto,
    UIEffect,
};

enum class HistoryBudgetPreset : uint8
{
    Full,
    High,
    Medium,
    Performance,
    Low,
};

enum class HistoryBudgetPriority : uint8
{
    Core,
    Secondary,
    Decorative,
    Distortion,
};

enum class HistoryBudgetDensityBias : uint8
{
    Dense,
    Normal,
    Sparse,
};

enum class HistoryBudgetUpdateRate : uint8
{
    EveryFrame,
    Every2Frames,
};

struct HistorySourceGroupBudgetData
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

struct HistoryBudgetData
{
    HistoryBudgetPreset preset{ HistoryBudgetPreset::Full };
    bool preserveLength{ true };
    bool sharedSourceHistory{ true };
    float trailDensityScale{ 1.f };
    float spriteStampDensityScale{ 1.f };
    float ribbonDensityScale{ 1.f };
    float distortionDensityScale{ 1.f };
    HistoryBudgetUpdateRate updateRate{ HistoryBudgetUpdateRate::EveryFrame };
    vector<HistorySourceGroupBudgetData> sourceGroups{};
};

struct EmitterHistoryBudgetData
{
    HistoryBudgetPriority priority{ HistoryBudgetPriority::Core };
    HistoryBudgetDensityBias densityBias{ HistoryBudgetDensityBias::Normal };
    float lengthScale{ 1.f };
};

enum class EmitterScreenAlignment : uint8
{
    Square,
    FacingCameraPosition,
    Rectangle,
    Velocity,
    AwayFromCenter,
    WorldPlaneXY,
    WorldPlaneXZ,
    TypeSpecific,
    FacingCameraDistanceBlend,
    WorldUpFacingCamera,
};

// 정렬 방식이 AwayFromCenter나 Velocity일 때 기준 방향을 어떻게 쓸지 정한다
enum class EmitterDirectionalAlignmentMode : uint8
{
    LookDirection, // 스프라이트 카드가 기준 방향을 바라본다
    TextureAxis,   // 카드는 카메라를 바라본 채로 두고, 텍스처 축만 기준 방향에 맞춰 돌린다
};

// TextureAxis 방식에서 기준 방향(중심에서 바깥쪽, 또는 속도 방향)에 맞출 텍스처 축
enum class EmitterSpriteTextureAxis : uint8
{
    X, // 가로 축
    Y, // 세로 축
};

enum class EmitterSortMode : uint8
{
    None,
    ViewProjDepth,
    DistanceToView,
    AgeOldestFirst,
    AgeNewestFirst,
};

enum class EmitterSortPolicy : uint8
{
    None,
    EmitterDepth,
};

enum class DistributionValueKind : uint8
{
    Float,
    Vector2,
    Vector3,
    Color,
};

enum class DistributionMode : uint8
{
    Constant,
    Uniform,
    ConstantCurve,
    UniformCurve,
    ParticleParameter,
};

constexpr bool Is_DistributionModeEditable(DistributionMode mode)
{
    return mode == DistributionMode::Constant ||
           mode == DistributionMode::Uniform ||
           mode == DistributionMode::ConstantCurve;
}

enum class DistributionRandomSeedMode : uint8
{
    Default,
    Manual,
};

// 범위에서 값을 무작위로 뽑는 분포와 모듈의 시드 설정
// 같은 범위를 쓰는 모듈끼리도 시드를 달리해 서로 다르면서 매번 같은 결과를 내게 한다
struct DistributionRandomSeedData
{
    DistributionRandomSeedMode mode{ DistributionRandomSeedMode::Default };
    uint32 manualSeed{ 0 };
    bool useInstanceSeed{ false };
};

// 커브 key 다음 구간을 잇는 방식. Float, Vec2, Vec3, Color 커브가 함께 쓴다
enum class FloatCurveInterpolationMode : uint8
{
    Linear,           // 직선으로 잇는다
    Constant,         // 다음 key 전까지 값을 유지한다
    CurveAuto,        // 아직 구현하지 않아 에디터에서 고를 수 없다
    CurveUser,        // 아직 구현하지 않아 에디터에서 고를 수 없다
    CurveBreak,       // 아직 구현하지 않아 에디터에서 고를 수 없다
    CurveAutoClamped, // 기울기를 자동으로 정하는 곡선. 지금 고를 수 있는 곡선 모드는 이것뿐이다
};

struct FloatCurveKeyData
{
    float time{ 0.f };                         // 커브 가로축 위치(0~1)
    float value{ 0.f };
    float arriveTangent{ 0.f };                // key로 들어오는 기울기
    float leaveTangent{ 0.f };                 // key에서 나가는 기울기
    FloatCurveInterpolationMode interpolationMode{
        FloatCurveInterpolationMode::Linear }; // 이 key부터 다음 key까지 잇는 방식
};

struct ConstantCurveFloatDistributionData
{
    vector<FloatCurveKeyData> keys{
        FloatCurveKeyData{ 0.f, 0.f, 0.f, 0.f, FloatCurveInterpolationMode::Linear },
        FloatCurveKeyData{ 1.f, 0.f, 0.f, 0.f, FloatCurveInterpolationMode::Linear }
    };
};

// 축마다 따로 기울기를 갖지만 time과 보간 방식은 모든 축이 함께 쓴다
struct Vector2CurveKeyData
{
    float time{ 0.f };                         // 커브 가로축 위치(0~1)
    Vec2 value{ 0.f, 0.f };
    Vec2 arriveTangent{};                      // key로 들어오는 축별 기울기
    Vec2 leaveTangent{};                       // key에서 나가는 축별 기울기
    FloatCurveInterpolationMode interpolationMode{
        FloatCurveInterpolationMode::Linear }; // 이 key부터 다음 key까지 잇는 방식
};

struct ConstantCurveVector2DistributionData
{
    vector<Vector2CurveKeyData> keys{
        Vector2CurveKeyData{ 0.f, Vec2{ 0.f, 0.f }, Vec2{}, Vec2{}, FloatCurveInterpolationMode::Linear },
        Vector2CurveKeyData{ 1.f, Vec2{ 0.f, 0.f }, Vec2{}, Vec2{}, FloatCurveInterpolationMode::Linear }
    };
};

// 축마다 따로 기울기를 갖지만 time과 보간 방식은 모든 축이 함께 쓴다
struct Vector3CurveKeyData
{
    float time{ 0.f };                         // 커브 가로축 위치(0~1)
    Vec3 value{ 0.f, 0.f, 0.f };
    Vec3 arriveTangent{};                      // key로 들어오는 축별 기울기
    Vec3 leaveTangent{};                       // key에서 나가는 축별 기울기
    FloatCurveInterpolationMode interpolationMode{
        FloatCurveInterpolationMode::Linear }; // 이 key부터 다음 key까지 잇는 방식
};

struct ConstantCurveVector3DistributionData
{
    vector<Vector3CurveKeyData> keys{
        Vector3CurveKeyData{ 0.f, Vec3{ 0.f, 0.f, 0.f }, Vec3{}, Vec3{}, FloatCurveInterpolationMode::Linear },
        Vector3CurveKeyData{ 1.f, Vec3{ 0.f, 0.f, 0.f }, Vec3{}, Vec3{}, FloatCurveInterpolationMode::Linear }
    };
};

// 색상 커브는 RGB만 쓴다. alpha는 모듈의 별도 Float 분포가 맡으므로 key의 A는 저장하지도 편집하지도 않는다
struct ColorCurveKeyData
{
    float time{ 0.f };                         // 커브 가로축 위치(0~1)
    Color value{ 1.f, 1.f, 1.f, 1.f };
    Color arriveTangent{};                     // key로 들어오는 RGB 기울기
    Color leaveTangent{};                      // key에서 나가는 RGB 기울기
    FloatCurveInterpolationMode interpolationMode{
        FloatCurveInterpolationMode::Linear }; // 이 key부터 다음 key까지 잇는 방식
};

struct ConstantCurveColorDistributionData
{
    vector<ColorCurveKeyData> keys{
        ColorCurveKeyData{ 0.f, Color{ 1.f, 1.f, 1.f, 1.f }, Color{}, Color{}, FloatCurveInterpolationMode::Linear },
        ColorCurveKeyData{ 1.f, Color{ 1.f, 1.f, 1.f, 1.f }, Color{}, Color{}, FloatCurveInterpolationMode::Linear }
    };
};

struct ConstantFloatDistributionData
{
    float value{ 0.f };
};

struct UniformFloatDistributionData
{
    float minValue{ 0.f };
    float maxValue{ 0.f };
    DistributionRandomSeedData randomSeed{};
};

// 모듈 값 하나를 상수, 범위 무작위, 커브 중 하나로 정한다. Vector2, Vector3, Color 분포도 같은 구조다
// Make_* 함수는 mode와 payload에 담긴 타입을 함께 맞춰 만든다
struct FloatDistributionData
{
    using Payload = variant<
        ConstantFloatDistributionData,
        UniformFloatDistributionData,
        ConstantCurveFloatDistributionData>;

    DistributionMode mode{ DistributionMode::Constant };
    Payload payload{ ConstantFloatDistributionData{} };

    static FloatDistributionData Make_Constant(float value)
    {
        FloatDistributionData data{};
        data.mode = DistributionMode::Constant;
        data.payload = ConstantFloatDistributionData{ value };
        return data;
    }

    static FloatDistributionData Make_Uniform(float minValue, float maxValue)
    {
        FloatDistributionData data{};
        data.mode = DistributionMode::Uniform;
        data.payload = UniformFloatDistributionData{ .minValue = minValue, .maxValue = maxValue };
        return data;
    }

    static FloatDistributionData Make_ConstantCurve(float value)
    {
        FloatDistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveFloatDistributionData{
            {
                FloatCurveKeyData{ 0.f, value, 0.f, 0.f, FloatCurveInterpolationMode::Linear },
                FloatCurveKeyData{ 1.f, value, 0.f, 0.f, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }

    static FloatDistributionData Make_ConstantCurve(float startValue, float endValue)
    {
        FloatDistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveFloatDistributionData{
            {
                FloatCurveKeyData{ 0.f, startValue, 0.f, 0.f, FloatCurveInterpolationMode::Linear },
                FloatCurveKeyData{ 1.f, endValue, 0.f, 0.f, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }
};

struct ConstantVector2DistributionData
{
    Vec2 value{ 0.f, 0.f };
};

struct UniformVector2DistributionData
{
    Vec2 minValue{ 0.f, 0.f };
    Vec2 maxValue{ 0.f, 0.f };
    DistributionRandomSeedData randomSeed{};
};

struct Vector2DistributionData
{
    using Payload = variant<
        ConstantVector2DistributionData,
        UniformVector2DistributionData,
        ConstantCurveVector2DistributionData>;

    DistributionMode mode{ DistributionMode::Constant };
    Payload payload{ ConstantVector2DistributionData{} };

    static Vector2DistributionData Make_Constant(const Vec2& value)
    {
        Vector2DistributionData data{};
        data.mode = DistributionMode::Constant;
        data.payload = ConstantVector2DistributionData{ value };
        return data;
    }

    static Vector2DistributionData Make_Uniform(const Vec2& minValue, const Vec2& maxValue)
    {
        Vector2DistributionData data{};
        data.mode = DistributionMode::Uniform;
        data.payload = UniformVector2DistributionData{ .minValue = minValue, .maxValue = maxValue };
        return data;
    }

    static Vector2DistributionData Make_ConstantCurve(const Vec2& value)
    {
        Vector2DistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveVector2DistributionData{
            {
                Vector2CurveKeyData{ 0.f, value, Vec2{}, Vec2{}, FloatCurveInterpolationMode::Linear },
                Vector2CurveKeyData{ 1.f, value, Vec2{}, Vec2{}, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }

    static Vector2DistributionData Make_ConstantCurve(const Vec2& startValue, const Vec2& endValue)
    {
        Vector2DistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveVector2DistributionData{
            {
                Vector2CurveKeyData{ 0.f, startValue, Vec2{}, Vec2{}, FloatCurveInterpolationMode::Linear },
                Vector2CurveKeyData{ 1.f, endValue, Vec2{}, Vec2{}, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }
};

struct ConstantVector3DistributionData
{
    Vec3 value{ 0.f, 0.f, 0.f };
};

struct UniformVector3DistributionData
{
    Vec3 minValue{ 0.f, 0.f, 0.f };
    Vec3 maxValue{ 0.f, 0.f, 0.f };
    DistributionRandomSeedData randomSeed{};
};

struct Vector3DistributionData
{
    using Payload = variant<
        ConstantVector3DistributionData,
        UniformVector3DistributionData,
        ConstantCurveVector3DistributionData>;

    DistributionMode mode{ DistributionMode::Constant };
    Payload payload{ ConstantVector3DistributionData{} };

    static Vector3DistributionData Make_Constant(const Vec3& value)
    {
        Vector3DistributionData data{};
        data.mode = DistributionMode::Constant;
        data.payload = ConstantVector3DistributionData{ value };
        return data;
    }

    static Vector3DistributionData Make_Uniform(const Vec3& minValue, const Vec3& maxValue)
    {
        Vector3DistributionData data{};
        data.mode = DistributionMode::Uniform;
        data.payload = UniformVector3DistributionData{ .minValue = minValue, .maxValue = maxValue };
        return data;
    }

    static Vector3DistributionData Make_ConstantCurve(const Vec3& value)
    {
        Vector3DistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveVector3DistributionData{
            {
                Vector3CurveKeyData{ 0.f, value, Vec3{}, Vec3{}, FloatCurveInterpolationMode::Linear },
                Vector3CurveKeyData{ 1.f, value, Vec3{}, Vec3{}, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }

    static Vector3DistributionData Make_ConstantCurve(const Vec3& startValue, const Vec3& endValue)
    {
        Vector3DistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveVector3DistributionData{
            {
                Vector3CurveKeyData{ 0.f, startValue, Vec3{}, Vec3{}, FloatCurveInterpolationMode::Linear },
                Vector3CurveKeyData{ 1.f, endValue, Vec3{}, Vec3{}, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }
};

struct ConstantColorDistributionData
{
    Color value{ 1.f, 1.f, 1.f, 1.f };
};

struct UniformColorDistributionData
{
    Color minValue{ 1.f, 1.f, 1.f, 1.f };
    Color maxValue{ 1.f, 1.f, 1.f, 1.f };
    DistributionRandomSeedData randomSeed{};
};

struct ColorDistributionData
{
    using Payload = variant<
        ConstantColorDistributionData,
        UniformColorDistributionData,
        ConstantCurveColorDistributionData>;

    DistributionMode mode{ DistributionMode::Constant };
    Payload payload{ ConstantColorDistributionData{} };

    static ColorDistributionData Make_Constant(const Color& value)
    {
        ColorDistributionData data{};
        data.mode = DistributionMode::Constant;
        data.payload = ConstantColorDistributionData{ value };
        return data;
    }

    static ColorDistributionData Make_Uniform(const Color& minValue, const Color& maxValue)
    {
        ColorDistributionData data{};
        data.mode = DistributionMode::Uniform;
        data.payload = UniformColorDistributionData{ .minValue = minValue, .maxValue = maxValue };
        return data;
    }

    static ColorDistributionData Make_ConstantCurve(const Color& value)
    {
        ColorDistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveColorDistributionData{
            {
                ColorCurveKeyData{ 0.f, value, Color{}, Color{}, FloatCurveInterpolationMode::Linear },
                ColorCurveKeyData{ 1.f, value, Color{}, Color{}, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }

    static ColorDistributionData Make_ConstantCurve(const Color& startValue, const Color& endValue)
    {
        ColorDistributionData data{};
        data.mode = DistributionMode::ConstantCurve;
        data.payload = ConstantCurveColorDistributionData{
            {
                ColorCurveKeyData{ 0.f, startValue, Color{}, Color{}, FloatCurveInterpolationMode::Linear },
                ColorCurveKeyData{ 1.f, endValue, Color{}, Color{}, FloatCurveInterpolationMode::Linear }
            }
        };
        return data;
    }
};

struct ParticleSystemAuthoringData
{
    bool autoDeactivate{ true };
};

// 이미터를 어떤 모양으로 그릴지 정한다. None이면 스프라이트이다
enum class AuthoringTypeDataKind : uint8
{
    None,
    Trail,
    Mesh,
    Ribbon,
    SourceHistorySpriteTrail,
    Beam,
};

// Beam 경로를 시작점과 끝점으로 정할지, 시작점과 방향, 길이로 정할지 고른다
enum class BeamEndpointMode : uint8
{
    StartEnd,
    DirectionLength,
};

enum class BeamBranchPreset : uint8
{
    EndGuided,
    DownStrike,
    Entangle,
    ShortCrack,
};

// 로컬 좌표에 고정된 경로를 따라 그리는 Beam 설정
// 경로의 흔들림과 가지는 seed로 정해지므로 같은 설정이면 매번 같은 모양이 나온다
struct BeamTypeData
{
    BeamEndpointMode endpointMode{ BeamEndpointMode::StartEnd };
    Vec3 localStart{ 0.f, 2.f, 0.f };
    Vec3 localEnd{ 0.f, -2.f, 0.f };                              // StartEnd 모드에서만 쓴다
    Vec3 localDirection{ 0.f, -1.f, 0.f };                        // DirectionLength 모드에서만 쓴다
    float length{ 4.f };                                          // DirectionLength 모드에서만 쓴다
    uint32 segmentCount{ 8 };                                     // 경로를 나누는 선분 수
    float noiseAmplitude{ 0.f };                                  // 경로가 흔들리는 크기
    uint32 seed{ 1 };
    uint32 stripCount{ 1 };                                       // 같은 시작점에서 뻗는 줄기 수
    float endSpreadRadius{ 0.f };                                 // 줄기마다 끝점이 기준 끝점 주변으로 흩어지는 반경
    float lengthVariance{ 0.f };                                  // 줄기마다 길이가 달라지는 정도
    BeamBranchPreset branchPreset{ BeamBranchPreset::EndGuided };
    bool branchEnabled{ false };                                  // 줄기에서 짧은 가지를 뻗을지
    uint32 branchCount{ 0 };                                      // 줄기 하나당 최대 가지 수
    float branchChance{ 1.f };                                    // 가지 후보마다 실제로 뻗을 확률
    uint32 branchSegmentCount{ 3 };
    float branchLength{ 0.75f };
    float branchLengthVariance{ 0.25f };
    // 줄기 경로 위 비율(0~1)로, 이 구간 안에서 가지가 시작한다
    float branchStartMin{ 0.2f };
    float branchStartMax{ 0.85f };
    float branchSpreadRadius{ 0.5f };                             // 가지 끝이 줄기 진행 방향에서 벗어나는 반경
    float branchEndSpreadRadius{ 0.5f };                          // EndGuided: 가지 목표점이 Beam 끝점 주변으로 흩어지는 반경
    float branchOutwardAmount{ 0.25f };                           // EndGuided: 가지가 시작 직후 줄기에서 벌어지는 정도
    float branchCurveAmount{ 0.5f };                              // EndGuided: 가지가 목표점으로 모이며 휘는 정도
    float branchDownLength{ 1.f };                                // DownStrike: 가지가 아래 방향으로 뻗는 길이
    float branchEntangleRadius{ 0.35f };                          // Entangle: 가지가 줄기 주변을 감는 반경
    float branchEntangleAdvance{ 0.25f };                         // Entangle: 가지 목표점이 줄기를 따라 앞서는 비율
    float branchCrackLength{ 0.5f };                              // ShortCrack: 가지가 시작점 주변으로 짧게 뻗는 길이
    float branchCrackSpreadRadius{ 0.25f };                       // ShortCrack: 가지 끝이 바깥쪽으로 퍼지는 반경
    float branchWidthScale{ 0.45f };                              // 줄기 폭에 곱하는 가지 폭 배율
    uint32 branchSeedOffset{ 1009 };                              // seed에 섞어 가지 모양을 줄기 모양과 다르게 만든다
    float baseWidth{ 0.25f };                                     // SizeByLife를 곱하기 전 폭
    float tilingDistance{ 0.f };                                  // 0 이하면 텍스처를 전체 길이에 늘이고, 양수면 이 거리마다 반복한다
};

// 곡선 세부 값(sampleSpacing, curveSubdivision, smoothTangent 등)을 한 번에 정하는 프리셋
// Custom이 아니면 에디터가 프리셋 값으로 덮어쓴다. 아래로 갈수록 샘플이 촘촘하다
enum class TrailCurveQuality : uint8
{
    Basic,
    Smooth,      // 휘두르는 궤적이 부드럽게 보이도록 샘플을 늘린다
    HighQuality,
    Custom,      // 세부 값을 직접 편집한다
};

// TrailCurveQuality와 같은 방식의 Ribbon, SourceHistorySpriteTrail용 프리셋
enum class RibbonCurveQuality : uint8
{
    Basic,
    Smooth,
    HighQuality,
    Custom,      // 세부 값을 직접 편집한다
};

struct EmptyTypeData
{};

enum class SourceHistoryRibbonSourceMode : uint8
{
    SelfRoot,
    ParticleEmitter,
    SourceEmitter, // 예전 파일 호환용. 읽을 때 sourceEmitterId가 있으면 ParticleEmitter, 없으면 SelfRoot로 바꾼다
};

enum class SourceHistorySpriteTrailStampSpawnMode : uint8
{
    Distance,
    Time,
};

enum class SourceHistorySpriteTrailDirectionMode : uint8
{
    PathTangent,
    CameraFacing,
    VelocityTextureAxis,
};

// 대상이 지나간 위치를 기록해 그 경로를 따라 띠를 그리는 Ribbon 설정
struct RibbonTypeData
{
    SourceHistoryRibbonSourceMode sourceMode{
        SourceHistoryRibbonSourceMode::SelfRoot };                // SelfRoot면 이미터 루트를, ParticleEmitter면 다른 이미터의 파티클을 따라간다
    uint32 sourceEmitterId{};                                     // ParticleEmitter 모드에서 따라갈 이미터 id
    uint32 followerLaneCount{ 1 };                                // ParticleEmitter 모드에서 동시에 따라갈 대표 파티클 수 상한
    RibbonCurveQuality curveQuality{ RibbonCurveQuality::Basic };
    uint32 maxSampleCount{ 64 };                                  // 띠 하나가 기록해 두는 위치 수 상한
    float sampleSpacing{ 0.08f };                                 // 대상이 이 거리 이상 움직이면 위치를 새로 기록한다
    uint32 curveSubdivision{ 4 };                                 // 기록한 위치 사이마다 곡선으로 채우는 최대 점 수
    bool smoothTangent{ false };                                  // 앞뒤 위치의 평균으로 경로를 다듬는다. 모든 프리셋이 끄므로 Custom에서만 켤 수 있다
    float sampleInterval{ 0.f };                                  // 0보다 크면 멈추거나 느린 대상도 이 시간마다 위치를 기록한다
    float maxLength{ 0.f };                                       // 머리부터 그릴 최대 길이. 이 길이까지 늘이는 것이 아니라 넘는 부분을 자른다
    float tailFadeLength{ 0.f };                                  // maxLength 끝에서 이 거리만큼 alpha를 줄인다
    bool laneSpawnFadeInEnabled{ true };                          // 새 띠가 생길 때 폭을 0에서 키운다
    float laneSpawnFadeInDuration{ 0.08f };
    float baseWidth{ 0.3f };                                      // SizeByLife를 곱하기 전 폭
    float tilingDistance{ 0.f };                                  // 0 이하면 텍스처를 그리는 길이에 늘이고, 양수면 이 거리마다 반복한다
    bool autoLifeFade{ false };                                   // 기록한 지 오래된 위치일수록 alpha를 줄여 꼬리가 사라지게 한다
    bool tailCollapseOnIdle{ true };                              // 대상이 느리거나 멈추면 기록한 위치를 대상 쪽으로 당겨 꼬리를 줄인다
    float tailCollapseSpeed{ 10.f };
    bool useManualRoll{ false };                                  // 띠가 펼쳐지는 방향을 진행 방향 축으로 더 돌린다
    float manualRollDegrees{ 0.f };
};

// 대상이 지나간 경로 위에 짧은 스프라이트 카드를 찍어 꼬리를 만드는 설정
// 경로 기록 field는 RibbonTypeData와 뜻이 같다
struct SourceHistorySpriteTrailTypeData
{
    SourceHistoryRibbonSourceMode sourceMode{ SourceHistoryRibbonSourceMode::SelfRoot };
    uint32 sourceEmitterId{};
    uint32 followerLaneCount{ 1 };
    float sampleLifetime{ 0.35f };
    RibbonCurveQuality curveQuality{ RibbonCurveQuality::Basic };
    float sampleSpacing{ 0.08f };
    uint32 curveSubdivision{ 4 };
    bool smoothTangent{ true };
    float maxLength{ 0.f };
    SourceHistorySpriteTrailStampSpawnMode stampSpawnMode{ SourceHistorySpriteTrailStampSpawnMode::Distance };
    float stampSpacing{ 0.12f };
    float stampInterval{ 0.03f };
    uint32 maxStampCount{ 128 };
    float cardLength{ 0.45f };
    float cardWidth{ 0.08f };
    SourceHistorySpriteTrailDirectionMode directionMode{ SourceHistorySpriteTrailDirectionMode::PathTangent };
    EffectSpriteTextureAxis textureAxis{ EffectSpriteTextureAxis::Y };
    bool flipU{ false };
    bool flipV{ false };
    float rotationOffsetDegrees{ 0.f };
    float spawnJitter{ 0.f };
};

// 지나간 자취를 따라 띠를 그리는 Trail 설정
struct TrailTypeData
{
    float width{ 1.f };
    float segmentLifetime{ 0.25f };
    uint32 historyCount{ 32 };
    float uvTiling{ 1.f };          // 길이 방향 UV 반복 밀도. 본체와 mask 텍스처가 아니라 noise 텍스처에 쓴다
    float maxTrailLength{ 0.f };    // 머리부터 그릴 최대 길이. 0 이하면 제한하지 않는다
    float tailFadeLength{ 0.1f };   // maxTrailLength 끝에서 이 거리만큼 alpha를 줄인다
    bool autoLifeFade{ true };      // 기록한 지 오래된 위치일수록 alpha를 줄인다
    TrailCurveQuality curveQuality{
        TrailCurveQuality::Basic };
    float sampleSpacing{ 0.08f };   // 이동 거리가 이 간격을 넘으면 사이에 점을 채운다
    uint32 curveSubdivision{ 4 };   // 한 프레임에 채우는 사이 점 최대 수
    bool smoothTangent{ true };     // 앞뒤 점의 평균으로 곡선을 완만하게 다듬는다
    float sideFade{ 0.08f };        // 폭 방향 가장자리에서 alpha를 줄이는 정도
};

struct MeshTypeData
{
    string modelGuid{};
    string modelPath{};
    string assignedEffectMaterialGuid{};
    string assignedEffectMaterialPath{};
    bool hasAssignedMaterialInstance{ false };
    EffectMaterialInstanceData assignedMaterial{};
    Vec3 previewScale{ 1.f, 1.f, 1.f };
    bool useModelMaterials{ false };
};

using AuthoringTypeDataPayload = variant<
    EmptyTypeData,
    TrailTypeData,
    MeshTypeData,
    RibbonTypeData,
    SourceHistorySpriteTrailTypeData,
    BeamTypeData>;

// kind와 payload에 담긴 타입이 서로 맞아야 한다. None이면 EmptyTypeData이다
struct AuthoringTypeData
{
    AuthoringTypeDataKind kind{ AuthoringTypeDataKind::None };
    AuthoringTypeDataPayload payload{ EmptyTypeData{} };
};

// 모든 이미터가 하나씩 갖는 기본 설정. 머티리얼, 정렬, 루프와 재생 시간을 정한다
struct RequiredModuleData
{
    string rendererType{ "Sprite" };
    EffectMaterialInstanceData material{};

    Vec3 emitterOrigin{ 0.f, 0.f, 0.f };
    Vec3 emitterRotationDegrees{ 0.f, 0.f, 0.f };

    EmitterScreenAlignment screenAlignment{
        EmitterScreenAlignment::FacingCameraPosition };
    EmitterDirectionalAlignmentMode directionalAlignmentMode{
        EmitterDirectionalAlignmentMode::TextureAxis }; // screenAlignment가 AwayFromCenter나 Velocity일 때만 쓴다
    EmitterSpriteTextureAxis spriteTextureAxis{
        EmitterSpriteTextureAxis::Y };                  // directionalAlignmentMode가 TextureAxis일 때만 쓴다
    float spriteRollOffsetDegrees{ 0.f };               // 텍스처 그림의 방향을 맞추려고 더하는 고정 회전 각도

    float minCameraBlendDistance{ 0.f };
    float maxCameraBlendDistance{ 0.f };
    bool useLocalSpace{ true };
    EmitterSortPolicy sortPolicy{ EmitterSortPolicy::None };
    int32 sortLayer{ 0 };
    EmitterSortMode sortMode{ EmitterSortMode::None };
    float sortBias{ 0.f };
    float cameraMotionBlurAmount{ 0.f };
    bool clearExistingParticlesOnInit{ false };
    uint32 loopCount{ 0 }; // 0이면 끝없이 반복한다
    float duration{ 1.f };
    float durationLow{ 0.f };
    bool useDurationRange{ false };
    bool recalculateDurationEachLoop{ false };
    float delay{ 0.f };
    float delayLow{ 0.f };
    bool useDelayRange{ false };
    bool delayFirstLoopOnly{ false };
    bool killOnDeactivate{ false };
    bool killOnCompleted{ false };
    bool useMaxDrawCount{ true };
    uint32 maxDrawCount{ 500 };
};

struct SpawnModuleData
{
    struct ParticleBurstData
    {
        float time{ 0.f };
        uint32 count{ 16 };
    };

    bool processSpawnRate{ true };
    FloatDistributionData spawnRate{ FloatDistributionData::Make_Constant(10.f) };
    FloatDistributionData spawnRateScale{ FloatDistributionData::Make_Constant(1.f) };
    bool processBurstList{ true };
    vector<ParticleBurstData> burstList{ ParticleBurstData{} };
    FloatDistributionData burstScale{ FloatDistributionData::Make_Constant(1.f) };
    uint32 maxParticleCount{ 64 };
};

struct LifetimeModuleData
{
    FloatDistributionData lifeTime{ FloatDistributionData::Make_Uniform(0.5f, 1.f) };
};

struct InitialLocationModuleData
{
    Vector3DistributionData location{ Vector3DistributionData::Make_Constant(Vec3{ 0.f, 0.f, 0.f }) };
};

enum class SphereLocationSpawnMode : uint8
{
    Volume,
    Surface,
};

enum class SphereLocationPlacementMode : uint8
{
    Random,
    EvenByParticleIndex,
};

struct SphereLocationModuleData
{
    Vec3 offset{ 0.f, 0.f, 0.f };
    float radius{ 1.f };
    SphereLocationSpawnMode spawnMode{ SphereLocationSpawnMode::Volume };
    SphereLocationPlacementMode placementMode{ SphereLocationPlacementMode::Random };
    DistributionRandomSeedData randomSeed{};
};

enum class PlaneRadialLocationPlane : uint8
{
    XY,
    XZ,
    YZ,
    CameraFacing,
};

enum class PlaneRadialLocationShape : uint8
{
    Rectangle,
    Disc,
    Ring,
    Arc,
};

enum class PlaneRadialLocationPlacementMode : uint8
{
    Random,
    EvenByParticleIndex,
};

struct PlaneRadialLocationModuleData
{
    PlaneRadialLocationPlane plane{ PlaneRadialLocationPlane::XY };
    PlaneRadialLocationShape shape{ PlaneRadialLocationShape::Disc };
    PlaneRadialLocationPlacementMode placementMode{ PlaneRadialLocationPlacementMode::Random };
    Vec3 offset{ 0.f, 0.f, 0.f };
    FloatDistributionData uDistribution{ FloatDistributionData::Make_Uniform(-0.5f, 0.5f) };
    FloatDistributionData vDistribution{ FloatDistributionData::Make_Uniform(-0.5f, 0.5f) };
    FloatDistributionData radiusDistribution{ FloatDistributionData::Make_Uniform(0.f, 1.f) };
    FloatDistributionData angleDegreesDistribution{ FloatDistributionData::Make_Uniform(0.f, 360.f) };
    float thickness{ 0.f };
};

enum class CylinderLocationAxis : uint8
{
    LocalX,
    LocalY,
    LocalLook,
};

enum class CylinderLocationSpawnMode : uint8
{
    SideSurface,
    Volume,
};

enum class CylinderLocationPlacementMode : uint8
{
    Random,
    EvenByParticleIndex,
};

struct CylinderLocationModuleData
{
    CylinderLocationAxis axis{ CylinderLocationAxis::LocalLook };
    CylinderLocationSpawnMode spawnMode{ CylinderLocationSpawnMode::SideSurface };
    CylinderLocationPlacementMode placementMode{ CylinderLocationPlacementMode::Random };
    Vec3 offset{ 0.f, 0.f, 0.f };
    FloatDistributionData radiusDistribution{ FloatDistributionData::Make_Uniform(0.f, 1.f) };
    FloatDistributionData heightDistribution{ FloatDistributionData::Make_Uniform(-0.5f, 0.5f) };
    FloatDistributionData angleDegreesDistribution{ FloatDistributionData::Make_Uniform(0.f, 360.f) };
};

enum class PlaneRadialOrientationTargetKind : uint8
{
    Auto,
    Sprite2D,
    Mesh3D,
};

enum class PlaneRadialOrientationMode : uint8
{
    None,
    FaceRadialOut,
    FaceRadialIn,
    FaceTangentCW,
    FaceTangentCCW,
    FacePlaneNormal,
};

enum class PlaneRadialOrientationAxis : uint8
{
    PositiveX,
    NegativeX,
    PositiveY,
    NegativeY,
    PositiveZ,
    NegativeZ,
};

struct PlaneRadialOrientationModuleData
{
    PlaneRadialOrientationTargetKind targetKind{ PlaneRadialOrientationTargetKind::Auto };
    PlaneRadialOrientationMode orientationMode{ PlaneRadialOrientationMode::None };
    PlaneRadialOrientationAxis meshForwardAxis{ PlaneRadialOrientationAxis::PositiveZ };
    PlaneRadialOrientationAxis meshUpAxis{ PlaneRadialOrientationAxis::PositiveY };
    float tiltDegrees{ 0.f };
    float rollOffsetDegrees{ 0.f };
};

enum class CylinderOrientationMode : uint8
{
    None,
    FaceRadialOut,
    FaceRadialIn,
    FaceTangentCW,
    FaceTangentCCW,
    FaceCylinderAxisPositive,
    FaceCylinderAxisNegative,
};

struct CylinderOrientationModuleData
{
    PlaneRadialOrientationTargetKind targetKind{ PlaneRadialOrientationTargetKind::Auto };
    CylinderOrientationMode orientationMode{ CylinderOrientationMode::None };
    bool followOrbitOverLife{ false };
    PlaneRadialOrientationAxis meshForwardAxis{ PlaneRadialOrientationAxis::PositiveZ };
    PlaneRadialOrientationAxis meshUpAxis{ PlaneRadialOrientationAxis::PositiveY };
    float tiltDegrees{ 0.f };
    float rollOffsetDegrees{ 0.f };
};

enum class SphereRadialOrientationMode : uint8
{
    None,
    FaceRadialOut,
    FaceRadialIn,
};

struct SphereRadialOrientationModuleData
{
    SphereRadialOrientationMode orientationMode{ SphereRadialOrientationMode::None };
    PlaneRadialOrientationAxis meshForwardAxis{ PlaneRadialOrientationAxis::PositiveZ };
    PlaneRadialOrientationAxis meshUpAxis{ PlaneRadialOrientationAxis::PositiveY };
    float tiltDegrees{ 0.f };
    float rollOffsetDegrees{ 0.f };
};

enum class RibbonSpreadBasis : uint8
{
    CameraFacing,
    ViewUp,
    WorldUp,
    SourceUp,
    SourceRight,
};

struct RibbonOrientationModuleData
{
    RibbonSpreadBasis spreadBasis{ RibbonSpreadBasis::CameraFacing };
    float spreadAngleDegrees{ 0.f };
};

struct InitialSizeModuleData
{
    Vector2DistributionData size{ Vector2DistributionData::Make_Constant(Vec2{ 0.3f, 0.3f }) };
};

struct InitialMeshSizeModuleData
{
    Vector3DistributionData size{ Vector3DistributionData::Make_Constant(Vec3{ 0.1f, 0.1f, 0.1f }) };
};

struct InitialVelocityModuleData
{
    Vector3DistributionData velocity{ Vector3DistributionData::Make_Constant(Vec3{ 0.f, 0.f, 0.f }) };
    bool inWorldSpace{ false };
};

enum class InitialRadialVelocityCenterDirectionMode : uint8
{
    RandomUpward,
    PlaneRadial,
};

struct InitialRadialVelocityModuleData
{
    FloatDistributionData speed{ FloatDistributionData::Make_Uniform(1.f, 2.f) };
    Vec3 radialPivot{ 0.f, 0.f, 0.f };
    InitialRadialVelocityCenterDirectionMode centerDirectionMode{ InitialRadialVelocityCenterDirectionMode::RandomUpward };
    bool inWorldSpace{ false };
};

struct VelocityConeModuleData
{
    Vec3 axis{ 0.f, 1.f, 0.f };
    float angleDegrees{ 30.f };
    FloatDistributionData speed{ FloatDistributionData::Make_Uniform(1.f, 2.f) };
    bool inWorldSpace{ false };
};

enum class SourceMotionVelocityDirectionMode : uint8
{
    InheritSourceVelocity,
    SourceVelocityDirection,
    SourceVelocityOpposite,
    TrailTangent,
    TrailTangentOpposite,
    SideFromTangent,
    RandomSideFromTangent,
};

struct SourceMotionVelocityModuleData
{
    SourceMotionVelocityDirectionMode directionMode{ SourceMotionVelocityDirectionMode::TrailTangent };
    FloatDistributionData speed{ FloatDistributionData::Make_Constant(0.f) };
    float sourceSpeedScale{ 0.f };
    float spreadAngleDegrees{ 0.f };
};

enum class AccelerationTimeBasis : uint8
{
    ParticleLife,
    EmitterNormalizedTime,
};

struct AccelerationModuleData
{
    Vector3DistributionData acceleration{ Vector3DistributionData::Make_Constant(Vec3{ 0.f, 0.f, 0.f }) };
    AccelerationTimeBasis timeBasis{ AccelerationTimeBasis::ParticleLife };
    bool inWorldSpace{ true };
};

struct DragModuleData
{
    FloatDistributionData drag{ FloatDistributionData::Make_Constant(0.f) };
};

enum class VelocityOverLifeApplyChannel : uint8
{
    InitialVelocity,
    InitialRadialVelocity,
    VelocityCone,
    SourceMotionVelocity,
    AccelerationIntegratedVelocity,
};

// applyChannelMask 비트. VelocityOverLifeApplyChannel 순서대로 한 비트씩 쓴다
// 기본값은 가속도로 쌓인 속도를 뺀 나머지 성분에만 배율을 적용한다
inline constexpr uint32 kVelocityOverLifeApplyChannelInitialVelocityMask{ 1u << 0 };
inline constexpr uint32 kVelocityOverLifeApplyChannelInitialRadialVelocityMask{ 1u << 1 };
inline constexpr uint32 kVelocityOverLifeApplyChannelVelocityConeMask{ 1u << 2 };
inline constexpr uint32 kVelocityOverLifeApplyChannelSourceMotionVelocityMask{ 1u << 3 };
inline constexpr uint32 kVelocityOverLifeApplyChannelAccelerationIntegratedVelocityMask{ 1u << 4 };
inline constexpr uint32 kVelocityOverLifeApplyChannelAllMask{
    kVelocityOverLifeApplyChannelInitialVelocityMask |
    kVelocityOverLifeApplyChannelInitialRadialVelocityMask |
    kVelocityOverLifeApplyChannelVelocityConeMask |
    kVelocityOverLifeApplyChannelSourceMotionVelocityMask |
    kVelocityOverLifeApplyChannelAccelerationIntegratedVelocityMask
};
inline constexpr uint32 kVelocityOverLifeApplyChannelDefaultMask{
    kVelocityOverLifeApplyChannelAllMask & ~kVelocityOverLifeApplyChannelAccelerationIntegratedVelocityMask
};

struct VelocityOverLifeModuleData
{
    FloatDistributionData scaleOverLife{ FloatDistributionData::Make_ConstantCurve(1.f, 1.f) };
    uint32 applyChannelMask{ kVelocityOverLifeApplyChannelDefaultMask };
};

enum class EffectOrbitPivotMode : uint8
{
    EmitterOrigin,
    SpawnOrigin,
};

enum class EffectOrbitPlane : uint8
{
    XY,
    XZ,
    YZ,
};

enum class EffectOrbitOrientationMode : uint8
{
    Preserve,
    InheritOrbitAngle,
    FaceRadialOut,
    FaceTangent,
};

struct OrbitOverLifeModuleData
{
    EffectOrbitPivotMode pivotMode{ EffectOrbitPivotMode::EmitterOrigin };
    EffectOrbitPlane plane{ EffectOrbitPlane::XY };
    FloatDistributionData angleDegreesOverLife{ FloatDistributionData::Make_ConstantCurve(0.f, 0.f) };
    FloatDistributionData radiusScaleOverLife{ FloatDistributionData::Make_ConstantCurve(1.f, 1.f) };
    EffectOrbitOrientationMode orientationMode{ EffectOrbitOrientationMode::Preserve };
};

struct InitialRotationModuleData
{
    FloatDistributionData rotationDegrees{ FloatDistributionData::Make_Constant(0.f) };
};

struct RotationOverLifeModuleData
{
    FloatDistributionData rotationOverLife{ FloatDistributionData::Make_ConstantCurve(0.f, 0.f) };
};

struct SpriteTiltModuleData
{
    Vector2DistributionData tiltDegrees{ Vector2DistributionData::Make_Constant(Vec2{ 0.f, 0.f }) };
};

struct SpriteTiltOverLifeModuleData
{
    Vector2DistributionData tiltOverLife{ Vector2DistributionData::Make_ConstantCurve(Vec2{ 0.f, 0.f }) };
};

struct InitialRotationRateModuleData
{
    FloatDistributionData rotationRateDegrees{ FloatDistributionData::Make_Constant(0.f) };
};

struct RotationRateScaleByLifeModuleData
{
    FloatDistributionData scaleOverLife{ FloatDistributionData::Make_ConstantCurve(1.f, 1.f) };
};

struct InitialMeshRotationModuleData
{
    Vector3DistributionData rotationDegrees{ Vector3DistributionData::Make_Constant(Vec3{ 0.f, 0.f, 0.f }) };
};

struct MeshRotationOverLifeModuleData
{
    Vector3DistributionData rotationOverLife{ Vector3DistributionData::Make_ConstantCurve(Vec3{ 0.f, 0.f, 0.f }) };
};

enum class MeshDirectionAlignTargetMode : uint8
{
    Direction,
    Point,
};

enum class MeshDirectionAlignSpace : uint8
{
    Local,
    World,
};

enum class MeshDirectionAlignBlendMode : uint8
{
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut,
};

struct MeshDirectionAlignOverLifeModuleData
{
    MeshDirectionAlignTargetMode targetMode{ MeshDirectionAlignTargetMode::Direction };
    MeshDirectionAlignSpace space{ MeshDirectionAlignSpace::World };
    Vec3 target{ 0.f, 0.f, 1.f };
    PlaneRadialOrientationAxis meshForwardAxis{ PlaneRadialOrientationAxis::PositiveZ };
    PlaneRadialOrientationAxis meshUpAxis{ PlaneRadialOrientationAxis::PositiveY };
    FloatDistributionData alignmentProgress{ FloatDistributionData::Make_ConstantCurve(0.f, 0.f) };
    FloatDistributionData randomDelay{ FloatDistributionData::Make_Constant(0.f) };
    FloatDistributionData randomWeightScale{ FloatDistributionData::Make_Constant(1.f) };
    MeshDirectionAlignBlendMode blendMode{ MeshDirectionAlignBlendMode::Linear };
};

struct InitialMeshRotationRateModuleData
{
    Vector3DistributionData rotationRateDegrees{ Vector3DistributionData::Make_Constant(Vec3{ 0.f, 0.f, 0.f }) };
    bool inWorldSpace{ false };
};

struct MeshRotationRateScaleByLifeModuleData
{
    Vector3DistributionData scaleOverLife{ Vector3DistributionData::Make_ConstantCurve(Vec3{ 1.f, 1.f, 1.f }) };
};

struct InitialColorModuleData
{
    ColorDistributionData color{ ColorDistributionData::Make_Constant(Color{ 1.f, 1.f, 1.f, 1.f }) };
    // 생성할 때의 alpha. color의 A 대신 이 값을 쓴다
    FloatDistributionData alpha{ FloatDistributionData::Make_Constant(1.f) };
};

struct ColorOverLifeModuleData
{
    ColorDistributionData colorOverLife{ ColorDistributionData::Make_Constant(Color{ 1.f, 1.f, 1.f, 1.f }) };
    // 수명에 따른 alpha. 색상 변화와 따로 페이드 인/아웃을 잡는다
    FloatDistributionData alphaOverLife{ FloatDistributionData::Make_Constant(1.f) };
};

struct SubUVFrameOverLifeModuleData
{
    FloatDistributionData frameIndex{ FloatDistributionData::Make_ConstantCurve(0.f) };
    uint32 startFrame{ 0 };
    uint32 endFrame{ 0 };
    bool loop{ false };
    SubUVFramePlaybackMode playbackMode{ SubUVFramePlaybackMode::FixedFrame };
    float framesPerSecond{ 12.f };
    bool randomStartPhase{ false };
    DistributionRandomSeedData randomSeed{};
    bool perStripSubUVVariation{ false }; // 예전 Beam 파일 호환용. 켜져 있으면 randomStartPhase를 켠 것과 같다
};

struct SizeByLifeModuleData
{
    enum class AxisLock : uint8
    {
        None,
        X,
        Y,
    };

    Vector2DistributionData scaleOverLife{ Vector2DistributionData::Make_ConstantCurve(Vec2{ 1.f, 1.f }) };
    bool multiplyX{ true };
    bool multiplyY{ true };
    AxisLock axisLock{ AxisLock::None };
};

struct BeamEnvelopeOverLifeModuleData
{
    FloatDistributionData startRatioOverLife{ FloatDistributionData::Make_ConstantCurve(0.f) };
    FloatDistributionData endRatioOverLife{ FloatDistributionData::Make_ConstantCurve(1.f) };
    FloatDistributionData widthScaleOverLife{ FloatDistributionData::Make_ConstantCurve(1.f) };
};

struct MeshSizeByLifeModuleData
{
    Vector3DistributionData scaleOverLife{ Vector3DistributionData::Make_ConstantCurve(Vec3{ 1.f, 1.f, 1.f }) };
    bool multiplyX{ true };
    bool multiplyY{ true };
    bool multiplyZ{ true };
};

struct SpawnPerUnitModuleData
{
    FloatDistributionData spawnPerUnit{ FloatDistributionData::Make_Constant(50.f) };
    float unitScalar{ 1.f };
    float movementTolerance{ 0.001f };
    float maxFrameDistance{ 0.f };
};

enum class SourceHistorySpriteTrailPathFollowDirection : uint8
{
    TowardHead,
    TowardTail,
};

enum class SourceHistorySpriteTrailArrivalMode : uint8
{
    KillOnArrive,
    ClampAtEnd,
};

struct SourceHistorySpriteTrailPathFollowModuleData
{
    SourceHistorySpriteTrailPathFollowDirection direction{ SourceHistorySpriteTrailPathFollowDirection::TowardHead };
    FloatDistributionData speed{ FloatDistributionData::Make_Constant(1.f) };
    FloatDistributionData startDelay{ FloatDistributionData::Make_Constant(0.f) };
    SourceHistorySpriteTrailArrivalMode arrivalMode{ SourceHistorySpriteTrailArrivalMode::KillOnArrive };
};

enum class SourceHistorySpriteTrailPathReplayMode : uint8
{
    RecordedSpeed,
    FitDuration,
};

enum class SourceHistorySpriteTrailPathReplayStartMode : uint8
{
    TailFirst,
    AllAtOnce,
};

struct SourceHistorySpriteTrailPathReplayModuleData
{
    float delayTime{ 0.f };
    SourceHistorySpriteTrailPathReplayMode replayMode{ SourceHistorySpriteTrailPathReplayMode::RecordedSpeed };
    float speedScale{ 1.f };
    float drainDuration{ 0.35f };
    FloatDistributionData drainCurve{ FloatDistributionData::Make_ConstantCurve(0.f, 1.f) };
    SourceHistorySpriteTrailPathReplayStartMode startMode{ SourceHistorySpriteTrailPathReplayStartMode::TailFirst };
    SourceHistorySpriteTrailArrivalMode arrivalMode{ SourceHistorySpriteTrailArrivalMode::KillOnArrive };
};

enum class MaterialScalarModulationTargetField : uint8
{
    Intensity,
    OpacityPower,
    NoiseStrength,
    AlphaErosion,
    AlphaCutoff,
    CoreIntensity,
    OuterIntensity,
    CoreColor,
    RefractionIntensity,
    MainUVScrollSpeedScale,
    NoiseUVScrollSpeedScale,
    MaskUVScrollSpeedScale,
    FlowUVScrollSpeedScale,
    AlphaMultiplier,
};

enum class MaterialVec2ModulationTargetField : uint8
{
    MainUVOffset,
    NoiseUVOffset,
    MaskUVOffset,
    FlowUVOffset,
};

enum class MaterialScalarModulationOperation : uint8
{
    Multiply,
};

enum class MaterialScalarModulationTimeSource : uint8
{
    ParticleLife,
    EmitterTime,
};

struct MaterialScalarModulatorData
{
    bool enabled{ true };
    MaterialScalarModulationTargetField targetField{ MaterialScalarModulationTargetField::Intensity };
    MaterialScalarModulationOperation operation{ MaterialScalarModulationOperation::Multiply };
    MaterialScalarModulationTimeSource timeSource{ MaterialScalarModulationTimeSource::EmitterTime };
    FloatDistributionData distribution{ FloatDistributionData::Make_Constant(1.f) };
};

struct MaterialCoreColorRgbModulatorData
{
    bool enabled{ true };
    MaterialScalarModulationTimeSource timeSource{ MaterialScalarModulationTimeSource::EmitterTime };
    Vector3DistributionData distribution{ Vector3DistributionData::Make_Constant(Vec3{ 1.f, 0.85f, 0.45f }) };
};

struct MaterialVec2ModulatorData
{
    bool enabled{ true };
    MaterialVec2ModulationTargetField targetField{ MaterialVec2ModulationTargetField::MainUVOffset };
    MaterialScalarModulationTimeSource timeSource{ MaterialScalarModulationTimeSource::EmitterTime };
    Vector2DistributionData distribution{ Vector2DistributionData::Make_Constant(Vec2{ 0.f, 0.f }) };
};

struct MaterialScalarModulationModuleData
{
    vector<MaterialScalarModulatorData> modulators{};
    vector<MaterialCoreColorRgbModulatorData> coreColorRgbModulators{};
    vector<MaterialVec2ModulatorData> vec2Modulators{};
};

using AuthoringModuleData = variant<
    RequiredModuleData,
    SpawnModuleData,
    LifetimeModuleData,
    InitialLocationModuleData,
    SphereLocationModuleData,
    PlaneRadialLocationModuleData,
    CylinderLocationModuleData,
    InitialSizeModuleData,
    InitialMeshSizeModuleData,
    InitialVelocityModuleData,
    InitialRadialVelocityModuleData,
    VelocityConeModuleData,
    SourceMotionVelocityModuleData,
    AccelerationModuleData,
    DragModuleData,
    VelocityOverLifeModuleData,
    OrbitOverLifeModuleData,
    InitialRotationModuleData,
    SphereRadialOrientationModuleData,
    PlaneRadialOrientationModuleData,
    CylinderOrientationModuleData,
    RotationOverLifeModuleData,
    SpriteTiltModuleData,
    SpriteTiltOverLifeModuleData,
    InitialRotationRateModuleData,
    RotationRateScaleByLifeModuleData,
    InitialMeshRotationModuleData,
    MeshRotationOverLifeModuleData,
    MeshDirectionAlignOverLifeModuleData,
    InitialMeshRotationRateModuleData,
    MeshRotationRateScaleByLifeModuleData,
    InitialColorModuleData,
    ColorOverLifeModuleData,
    SubUVFrameOverLifeModuleData,
    SizeByLifeModuleData,
    BeamEnvelopeOverLifeModuleData,
    MeshSizeByLifeModuleData,
    SpawnPerUnitModuleData,
    RibbonOrientationModuleData,
    std::monostate, // ReSharper C++ 분석 문제를 피하려고 넣은 빈 자리이다
    SourceHistorySpriteTrailPathFollowModuleData,
    SourceHistorySpriteTrailPathReplayModuleData,
    MaterialScalarModulationModuleData>;

// 이미터에 붙은 모듈 하나. data에는 type에 대응하는 타입이 들어 있어야 한다
// key, displayName, summary, movable, removable은 파일에 저장하지 않고 Apply_AuthoringModuleMetadata()가 type에 맞춰 채운다
struct AuthoringModule
{
    uint32 id{};
    AuthoringModuleType type{ AuthoringModuleType::Required };
    string key{};
    wstring displayName{};
    wstring summary{};
    bool enabled{ true };
    bool movable{ true };
    bool removable{ true };
    AuthoringModuleData data{ RequiredModuleData{} };
};

struct AuthoringEmitter
{
    uint32 id{};
    string name{};
    string rendererType{ "Sprite" }; // 저장할 때는 이 값 대신 typeData.kind에서 다시 구한다
    EmitterRenderLayerOverride renderLayerOverride{ EmitterRenderLayerOverride::Auto };
    EmitterHistoryBudgetData historyBudget{};
    string resourceSummary{};
    string textureId{ "Effects/Textures/Shared/DefaultTexture.dds" };
    bool enabled{ true };
    bool previewDirty{ true };
    AuthoringTypeData typeData{};
    vector<AuthoringModule> modules{};
};

struct EffectAuthoringSelection
{
    EffectAuthoringSelectionKind kind{ EffectAuthoringSelectionKind::None };
    uint32 emitterId{};
    uint32 moduleId{};
};

// 이펙트 파일 하나에 해당하는 에디터 문서. EffectAuthoringJsonSerializer가 저장하고 읽는다
struct EffectAuthoringDocument
{
    string name{};
    ParticleSystemAuthoringData particleSystemData{};
    HistoryBudgetData historyBudget{};
    vector<AuthoringEmitter> emitters{};
};

NS_END
