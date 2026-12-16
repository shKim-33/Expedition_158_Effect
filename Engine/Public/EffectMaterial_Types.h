#pragma once

#include "Engine_Typedef.h"

NS_BEGIN(Engine)

// 텍스처 UV를 반복하거나 늘이는 방식
enum class EffectTextureUVTilingMode : uint32
{
    Wrap = 0,    // UV에 반복 배율을 곱하고 넘친 부분은 되풀이한다
    Stretch = 1, // 보이는 길이를 0~1로 맞춰 한 장을 늘인다
    Clamp = 2,   // UV에 반복 배율을 곱하고 넘친 부분은 가장자리 색으로 채운다
    Raw = 3,     // 받은 UV를 그대로 쓴다
    Mirror = 4,  // UV에 반복 배율을 곱하고 넘친 부분은 거울처럼 뒤집어 되풀이한다
};

// 텍스처 하나의 U축, V축별 UV 방식
struct EffectMaterialUVAxisPolicy
{
    EffectTextureUVTilingMode uPolicy{ EffectTextureUVTilingMode::Stretch };
    EffectTextureUVTilingMode vPolicy{ EffectTextureUVTilingMode::Stretch };
};

enum class EffectMaterialUVRotation : uint32
{
    None = 0,
    Rotate90CW,
    Rotate180,
    Rotate90CCW,
};

// 어떤 셰이더와 pass로 그릴지 정하는 머티리얼 분류
enum class EffectMaterialFamily : uint32
{
    Default = 0,      // 색과 불투명도로 그리는 기본 머티리얼
    SpriteDistortion, // 이미 그려진 화면을 밀어서 다시 읽는 왜곡 머티리얼
    MeshGlass,        // 메시 표면에 투명도, 테두리 빛, 가짜 조명 반사를 입히는 유리 머티리얼
    END,
};

// SpriteDistortion에서 왜곡이 미치는 범위의 모양
enum class EffectDistortionShapeMode : uint32
{
    None = 0,      // 카드 전체
    Radial,        // UV 중심에서 부드럽게 퍼지는 원
    Ring,          // UV 중심 둘레의 고리
    ShockwaveRing, // 수명에 따라 커지고 두께는 화면 픽셀 기준으로 유지되는 고리
    AirSheath = 4, // Trail 폭 방향으로 렌즈처럼 굴절시키는 공기막
    END,
};

// AirSheath가 flow 텍스처를 읽는 방식. 다른 모양에서는 쓰지 않는다
enum class EffectAirSheathMapInterpretation : uint32
{
    VectorField = 0,
    HeightGradient,
    ScalarModulation,
    END,
};

enum class EffectAirSheathMapScalarSource : uint32
{
    Red = 0,
    Green,
    Blue,
    Alpha,
    Luminance,
    END,
};

enum class EffectAirSheathMapVectorSpace : uint32
{
    Screen = 0,
    TrailLocal,
    BaseField,
    END,
};

enum class EffectAirSheathMapComposition : uint32
{
    Replace = 0,
    Add,
    Modulate,
    END,
};

enum class EffectMaterialBlendMode : uint32
{
    AlphaBlend = 0,
    Additive,
    Modulate,
    Masked,
    END,
};

enum class EffectMaterialAdditiveColorSource : uint32
{
    MainRGB = 0,
    TintedRGB,
    EmissiveColor,
    ConstantColor,
    END,
};

enum class EffectMaterialAdditiveAmountSource : uint32
{
    Alpha = 0,
    Red,
    Luminance,
    Mask,
    One,
    END,
};

enum class EffectMaterialAdditiveCoveragePolicy : uint32
{
    AmountOnly = 0,
    CoverageAndAmount,
    Independent,
    END,
};

// Additive 블렌드에서 무엇을 얼마나 더할지 정하는 값
struct EffectMaterialAdditiveContributionData
{
    EffectMaterialAdditiveColorSource colorSource{ EffectMaterialAdditiveColorSource::MainRGB };
    EffectMaterialAdditiveAmountSource amountSource{ EffectMaterialAdditiveAmountSource::Alpha };
    EffectMaterialAdditiveCoveragePolicy coveragePolicy{ EffectMaterialAdditiveCoveragePolicy::AmountOnly };
    float intensityScale{ 1.f };
    bool blackNeutral{ true };
    Color emissiveColor{ 1.f, 1.f, 1.f, 1.f };
    Color constantColor{ 1.f, 1.f, 1.f, 1.f };
};

// alpha에서 밝은 중심(core)과 바깥 후광(outer)을 만들어 내는 값
struct EffectMaterialCoreEmissiveData
{
    bool enabled{ false };
    Color coreColor{ 1.f, 0.85f, 0.45f, 1.f };
    float corePower{ 4.f };
    float coreIntensity{ 2.f };
    float outerPower{ 1.f };
    float outerIntensity{ 1.f };
};

// 머티리얼 프리셋에서 복사해 온 값. Copy_EffectMaterialInstanceToRuntimeDesc가 EffectRequiredMaterialRuntimeDesc로 옮긴다
// 스프라이트에서는 main 텍스처를 조명 받는 표면색이 아니라 발광색과 불투명도로 쓴다
struct EffectMaterialInstanceData
{
    string sourcePresetName{}; // 화면 표시용 원본 프리셋 이름. 프리셋과 연결을 유지하지는 않는다
    EffectMaterialFamily materialFamily{ EffectMaterialFamily::Default };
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

    Color tint{ 1.f, 1.f, 1.f, 1.f }; // 텍스처 색에 곱한다

    float intensity{ 1.f };       // 색 밝기 배율
    float opacityPower{ 1.f };    // 불투명도를 거듭제곱해 경계를 날카롭게 한다
    float alphaMultiplier{ 1.f }; // 최종 alpha에 곱한다
    float noiseStrength{ 0.f };   // noise 텍스처가 미치는 정도
    float alphaCutoff{ 0.f };     // alpha가 이보다 낮은 픽셀을 버린다. 지원하는 이미터만 쓴다
    float alphaErosion{ 0.f };    // mask, noise 값으로 alpha를 깎아 내는 정도. 지원하는 이미터만 쓴다
    string noiseSource{ "Red" };  // noise로 쓸 텍스처 채널 이름
    string maskSource{ "Alpha" }; // mask로 쓸 텍스처 채널 이름
    bool noiseInvert{ false };    // 값을 1 - x로 뒤집는다
    bool maskInvert{ false };     // 값을 1 - x로 뒤집는다

    // main, noise, mask, flow 텍스처마다 같은 UV 설정을 가진다
    // *UVScale : 반복 배율, *UVOffset : 시작 위치, *UVScrollSpeed : 초당 이동량, *UVRotation : 90도 단위 회전
    Vec2 mainUVScale{ 1.f, 1.f };
    Vec2 mainUVOffset{ 0.f, 0.f };
    Vec2 mainUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode mainUVTilingMode{ EffectTextureUVTilingMode::Stretch };
    EffectMaterialUVAxisPolicy mainUVPolicy{};
    EffectMaterialUVRotation mainUVRotation{ EffectMaterialUVRotation::None };
    Vec2 noiseUVScale{ 1.f, 1.f };
    Vec2 noiseUVOffset{ 0.f, 0.f };
    Vec2 noiseUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode noiseUVTilingMode{ EffectTextureUVTilingMode::Stretch };
    EffectMaterialUVAxisPolicy noiseUVPolicy{};
    EffectMaterialUVRotation noiseUVRotation{ EffectMaterialUVRotation::None };
    Vec2 maskUVScale{ 1.f, 1.f };
    Vec2 maskUVOffset{ 0.f, 0.f };
    Vec2 maskUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode maskUVTilingMode{ EffectTextureUVTilingMode::Stretch };
    EffectMaterialUVAxisPolicy maskUVPolicy{};
    EffectMaterialUVRotation maskUVRotation{ EffectMaterialUVRotation::None };
    Vec2 flowUVScale{ 1.f, 1.f };
    Vec2 flowUVOffset{ 0.f, 0.f };
    Vec2 flowUVScrollSpeed{ 0.f, 0.f };
    EffectTextureUVTilingMode flowUVTilingMode{ EffectTextureUVTilingMode::Stretch };
    EffectMaterialUVAxisPolicy flowUVPolicy{};
    EffectMaterialUVRotation flowUVRotation{ EffectMaterialUVRotation::None };

    EffectMaterialBlendMode blendMode{ EffectMaterialBlendMode::AlphaBlend };
    string opacitySource{ "Alpha" };                                                  // 불투명도로 쓸 텍스처 채널 이름
    EffectMaterialAdditiveContributionData additive{};
    EffectMaterialCoreEmissiveData coreEmissive{};
    float refractionIntensity{ 0.f };                                                 // 왜곡이 화면 UV를 미는 세기
    float refractionPresence{ 1.f };                                                  // 왜곡 전체에 곱하는 배율
    EffectDistortionShapeMode distortionShapeMode{ EffectDistortionShapeMode::None }; // 왜곡이 미치는 범위의 모양
    EffectAirSheathMapInterpretation airSheathMapInterpretation{ EffectAirSheathMapInterpretation::VectorField };
    EffectAirSheathMapScalarSource airSheathMapXSource{ EffectAirSheathMapScalarSource::Red };
    EffectAirSheathMapScalarSource airSheathMapYSource{ EffectAirSheathMapScalarSource::Green };
    EffectAirSheathMapVectorSpace airSheathMapVectorSpace{ EffectAirSheathMapVectorSpace::Screen };
    EffectAirSheathMapComposition airSheathMapComposition{ EffectAirSheathMapComposition::Replace };
    float airSheathMapInfluence{ 0.f };                                               // 0이면 flow 텍스처 없이 기본 공기막만 쓴다
    float distortionShapeRadius{ 0.45f };                                             // 스프라이트 UV 중심에서 잰 반경
    float distortionShapeThickness{ 0.10f };                                          // Ring은 UV 폭, ShockwaveRing은 화면 픽셀 반폭
    float distortionShapeSoftness{ 0.15f };                                           // Ring은 UV 감쇠 폭, ShockwaveRing은 화면 픽셀 감쇠 폭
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
};

NS_END
