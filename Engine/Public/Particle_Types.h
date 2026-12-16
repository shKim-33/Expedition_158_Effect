#pragma once

#include "Engine_Typedef.h"

NS_BEGIN(Engine)

inline constexpr uint32 kEffectDistributionCurveMaxKeys{ 8 };

// 파티클을 그릴 때 부르는 draw 함수
enum class PointParticleDrawMode : uint8
{
    Direct,                      // DrawInstanced
    DrawInstancedIndirect,       // args 버퍼로 DrawInstancedIndirect를 부른다
    DrawIndexedInstancedIndirect // args 버퍼로 DrawIndexedInstancedIndirect를 부른다
};

// SubUV 프레임을 고르는 방식
enum class SubUVFramePlaybackMode : uint8
{
    FixedFrame,      // startFrame 하나만 쓴다
    LifeProgress,    // 수명에 맞춰 startFrame에서 endFrame까지 넘긴다
    FramesPerSecond, // framesPerSecond 속도로 넘긴다
    RandomFrame,     // 범위 안에서 하나를 무작위로 고른다
};

// 스프라이트 파티클 하나의 인스턴스 버퍼 데이터. compute shader가 채운다
// ParticleInstanceLayout과 바이트 배치가 같아야 한다
struct ParticleInstanceVertex
{
    Vec4 right{};                                // right, up, look, translation이 월드 행렬의 네 행이다
    Vec4 up{};
    Vec4 look{};                                 // xyz는 속도 방향으로 정렬할 때도 쓴다
    Vec4 translation{};
    Vec2 lifeTime{};                             // x: 최대 수명, y: 지금까지 산 시간
    Vec4 startColor{ 1.f, 1.f, 1.f, 1.f };       // 태어날 때의 색
    Vec4 endColor{ 1.f, 1.f, 1.f, 1.f };         // 수명이 끝날 때의 색
    Vec4 subUVRect{ 0.f, 0.f, 1.f, 1.f };        // xy: UV 시작점, zw: UV 끝점
    Vec2 spriteTiltDegrees{};                    // roll을 적용한 뒤 카드의 X, Y축으로 기울이는 각도(도)
    Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f }; // 태어날 때 뽑아 둔 코어 색
};

// 스프라이트 파티클 셰이더의 입력 레이아웃
struct ParticleInstanceLayout
{
    static constexpr uint32 numElements = 11;

    // WORLD 0~3이 ParticleInstanceVertex의 right, up, look, translation이다
    static constexpr D3D11_INPUT_ELEMENT_DESC Elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 72, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 88, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 104, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32_FLOAT, 1, 120, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 128, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
};

// Trail 조각 하나의 인스턴스 버퍼 데이터. 필드 이름은 ParticleInstanceVertex를 따랐지만 뜻이 다르다
struct TrailInstanceVertex
{
    // 앞의 네 필드는 WORLD 0~3 자리를 쓰지만 행렬이 아니라 조각 사각형의 네 꼭짓점이다
    Vec4 right{};         // 현재 샘플의 base 위치
    Vec4 up{};            // 현재 샘플의 tip 위치
    Vec4 look{};          // 다음 샘플의 base 위치
    Vec4 translation{};   // 다음 샘플의 tip 위치
    Vec2 lifeTime{};      // x: 샘플 수명, y: 지난 시간
    Vec4 startColor{};
    Vec4 endColor{};
    Vec4 subUVRect{};     // xz: 폭 방향 UV의 양 끝, yw: 현재 샘플과 다음 샘플의 머리에서부터 잰 누적 거리
    Vec4 segmentParams{}; // x: 수명 진행률, y: 안 씀, z: alpha 배율, w: 가장자리 감쇠
    Vec4 coreColorRgb{ 1.f, 0.85f, 0.45f, 0.f };
};

// Trail 셰이더의 입력 레이아웃
struct TrailInstanceLayout
{
    static constexpr uint32 numElements = 11;

    static constexpr D3D11_INPUT_ELEMENT_DESC Elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 72, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 88, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 104, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 120, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 6, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 136, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
};

// MeshEmitter 셰이더의 입력 레이아웃. MeshEmitter::MeshInstanceVertex와 바이트 배치가 같아야 한다
struct EffectMeshInstanceLayout
{
    static constexpr uint32 numElements = 12;

    static constexpr D3D11_INPUT_ELEMENT_DESC Elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BINORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "INST_WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_LIFE", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 80, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_CORE_COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 96, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
};

// Ribbon 셰이더의 입력 레이아웃
// ComputeSourceHistoryRibbonEmitter::RibbonInstanceVertex와 바이트 배치가 같아야 한다
struct RibbonInstanceLayout
{
    static constexpr uint32 numElements = 11;

    static constexpr D3D11_INPUT_ELEMENT_DESC Elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 72, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 88, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 104, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 120, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 6, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 136, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
};

// Beam 셰이더의 입력 레이아웃
// ComputeGeneratedBeamEmitter::BeamInstanceVertex와 바이트 배치가 같아야 한다
struct BeamInstanceLayout
{
    static constexpr uint32 numElements = 11;

    static constexpr D3D11_INPUT_ELEMENT_DESC Elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 72, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 88, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 104, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 120, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 6, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 136, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
};

// SourceHistorySpriteTrail 셰이더의 입력 레이아웃
// ComputeSourceHistorySpriteTrailEmitter::StampInstanceVertex와 바이트 배치가 같아야 한다
struct SourceHistorySpriteTrailInstanceLayout
{
    static constexpr uint32 numElements = 9;

    static constexpr D3D11_INPUT_ELEMENT_DESC Elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "WORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "WORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 40, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "COLOR", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 56, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 72, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 88, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 104, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
};

// SubUVFrameOverLife 모듈의 값
struct PointParticleSubUVFrameOverLifeDesc
{
    bool enabled{ false };
    uint32 startFrame{ 0 };         // FixedFrame이면 고정 프레임, 나머지 방식에서는 시작 프레임
    uint32 endFrame{ 0 };
    bool loop{ false };             // FramesPerSecond에서 끝까지 가면 처음으로 돌아간다
    SubUVFramePlaybackMode playbackMode{
        SubUVFramePlaybackMode::FixedFrame };
    float framesPerSecond{ 12.f };
    bool randomStartPhase{ false }; // FramesPerSecond에서 파티클마다 다른 프레임부터 시작한다
    uint32 frameCurveKeyCount{ 1 };
    // frameCurve* : 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키). Values는 프레임 번호
    Vec4 frameCurveTimes{};
    Vec4 frameCurveTimesBlock1{};
    Vec4 frameCurveValues{};
    Vec4 frameCurveValuesBlock1{};
};

// float 값 하나를 바꾸는 커브. 여러 모듈이 함께 쓴다
struct PointParticleFloatCurveRuntimeDesc
{
    bool enabled{ false }; // false면 커브를 쓰지 않는다
    uint32 curveKeyCount{ 2 };

#pragma region curveKey*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
    Vec4 curveKeyTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyTimesBlock1{};
    Vec4 curveKeyValues{ 1.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyValuesBlock1{};
    Vec4 curveKeyArriveTangents{};
    Vec4 curveKeyArriveTangentsBlock1{};
    Vec4 curveKeyLeaveTangents{};
    Vec4 curveKeyLeaveTangentsBlock1{};
    Vec4 curveKeyModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 curveKeyModesBlock1{};
#pragma endregion
};

enum class PointParticleSizeByLifeAxisLock : uint8
{
    None,
    X,
    Y,
};

// SizeByLife 모듈의 값
struct PointParticleSizeByLifeDesc
{
    bool enabled{ false };
    // multiply*Start, multiply*End : 커브를 쓰지 않을 때의 수명 시작, 끝 배율
    float multiplyXStart{ 1.f };
    float multiplyXEnd{ 1.f };
    float multiplyYStart{ 1.f };
    float multiplyYEnd{ 1.f };
    bool multiplyX{ true }; // false면 X 배율을 1로 둔다
    bool multiplyY{ true }; // false면 Y 배율을 1로 둔다
    PointParticleSizeByLifeAxisLock axisLock{};
    uint32 curveKeyCount{ 2 };

#pragma region curveKey* (size by life)
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키). ValuesX, ValuesY는 X, Y 크기 배율
    Vec4 curveKeyTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyTimesBlock1{};
    Vec4 curveKeyValuesX{ 1.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyValuesXBlock1{};
    Vec4 curveKeyValuesY{ 1.f, 1.f, 0.f, 0.f };
    Vec4 curveKeyValuesYBlock1{};
    Vec4 curveKeyArriveTangentsX{};
    Vec4 curveKeyArriveTangentsXBlock1{};
    Vec4 curveKeyLeaveTangentsX{};
    Vec4 curveKeyLeaveTangentsXBlock1{};
    Vec4 curveKeyArriveTangentsY{};
    Vec4 curveKeyArriveTangentsYBlock1{};
    Vec4 curveKeyLeaveTangentsY{};
    Vec4 curveKeyLeaveTangentsYBlock1{};
    Vec4 curveKeyModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 curveKeyModesBlock1{};
#pragma endregion
};

// 난수를 뽑는 모듈마다 하나씩 가지는 seed 설정
struct PointParticleRandomSeedRuntimeDesc
{
    bool manualSeedEnabled{ false }; // true면 seed를 난수에 섞는다
    uint32 seed{ 0 };                // 0도 유효한 값이다
    bool useInstanceSeed{ false };   // true면 이펙트를 재생할 때마다 바뀌는 seed도 섞는다
};

// SpriteTilt 모듈의 값. 카드 면을 X, Y축으로 기울인다
struct PointParticleSpriteTiltDesc
{
    bool initialTiltEnabled{ false };
    Vec2 tiltDegreesMin{ 0.f, 0.f };        // 태어날 때의 기울기 범위(도)
    Vec2 tiltDegreesMax{ 0.f, 0.f };
    PointParticleRandomSeedRuntimeDesc tiltSeed{};
    bool tiltOverLifeEnabled{ false };
    bool tiltOverLifeCurveEnabled{ false }; // true면 수명에 따른 기울기를 커브로 계산한다
    Vec2 tiltOverLifeMin{ 0.f, 0.f };       // 커브를 쓰지 않을 때의 수명 시작, 끝 기울기(도)
    Vec2 tiltOverLifeMax{ 0.f, 0.f };
    PointParticleRandomSeedRuntimeDesc tiltOverLifeSeed{};
    uint32 tiltOverLifeCurveKeyCount{ 2 };

#pragma region tiltOverLifeCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
    Vec4 tiltOverLifeCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 tiltOverLifeCurveTimesBlock1{};
    Vec4 tiltOverLifeCurveValuesX{ 0.f, 0.f, 0.f, 0.f };
    Vec4 tiltOverLifeCurveValuesXBlock1{};
    Vec4 tiltOverLifeCurveValuesY{ 0.f, 0.f, 0.f, 0.f };
    Vec4 tiltOverLifeCurveValuesYBlock1{};
    Vec4 tiltOverLifeCurveArriveTangentsX{};
    Vec4 tiltOverLifeCurveArriveTangentsXBlock1{};
    Vec4 tiltOverLifeCurveLeaveTangentsX{};
    Vec4 tiltOverLifeCurveLeaveTangentsXBlock1{};
    Vec4 tiltOverLifeCurveArriveTangentsY{};
    Vec4 tiltOverLifeCurveArriveTangentsYBlock1{};
    Vec4 tiltOverLifeCurveLeaveTangentsY{};
    Vec4 tiltOverLifeCurveLeaveTangentsYBlock1{};
    Vec4 tiltOverLifeCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 tiltOverLifeCurveModesBlock1{};
#pragma endregion
};

// ColorOverLife 모듈의 커브. RGB와 alpha를 따로 담고 compute shader가 계산한다
struct PointParticleColorOverLifeCurveDesc
{
    bool colorCurveEnabled{ false }; // true면 RGB를 수명 진행률 커브로 계산한다
    bool alphaCurveEnabled{ false }; // true면 alpha를 수명 진행률 커브로 계산한다
    uint32 colorCurveKeyCount{ 2 };
    uint32 alphaCurveKeyCount{ 2 };

#pragma region alphaCurve* / colorCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
    Vec4 colorCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 colorCurveTimesBlock1{};
    Vec4 colorCurveValuesR{ 1.f, 1.f, 0.f, 0.f };
    Vec4 colorCurveValuesRBlock1{};
    Vec4 colorCurveValuesG{ 1.f, 1.f, 0.f, 0.f };
    Vec4 colorCurveValuesGBlock1{};
    Vec4 colorCurveValuesB{ 1.f, 1.f, 0.f, 0.f };
    Vec4 colorCurveValuesBBlock1{};
    Vec4 colorCurveArriveR{};
    Vec4 colorCurveArriveRBlock1{};
    Vec4 colorCurveArriveG{};
    Vec4 colorCurveArriveGBlock1{};
    Vec4 colorCurveArriveB{};
    Vec4 colorCurveArriveBBlock1{};
    Vec4 colorCurveLeaveR{};
    Vec4 colorCurveLeaveRBlock1{};
    Vec4 colorCurveLeaveG{};
    Vec4 colorCurveLeaveGBlock1{};
    Vec4 colorCurveLeaveB{};
    Vec4 colorCurveLeaveBBlock1{};
    Vec4 colorCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 colorCurveModesBlock1{};
    Vec4 alphaCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 alphaCurveTimesBlock1{};
    Vec4 alphaCurveValues{ 1.f, 1.f, 0.f, 0.f };
    Vec4 alphaCurveValuesBlock1{};
    Vec4 alphaCurveArrive{};
    Vec4 alphaCurveArriveBlock1{};
    Vec4 alphaCurveLeave{};
    Vec4 alphaCurveLeaveBlock1{};
    Vec4 alphaCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 alphaCurveModesBlock1{};
#pragma endregion
};

// InitialRadialVelocity에서 파티클이 중심과 겹쳐 방향을 정할 수 없을 때 쓰는 방향
enum class PointParticleInitialRadialVelocityCenterDirectionMode : uint32
{
    RandomUpward = 0,
    PlaneRadial = 1,
};

// SourceMotionVelocity가 따라가는 대상의 움직임에서 방향을 고르는 방식
enum class PointParticleSourceMotionVelocityDirectionMode : uint32
{
    InheritSourceVelocity = 0,
    SourceVelocityDirection = 1,
    SourceVelocityOpposite = 2,
    TrailTangent = 3,
    TrailTangentOpposite = 4,
    SideFromTangent = 5,
    RandomSideFromTangent = 6,
};

// Acceleration 커브의 가로축으로 쓸 시간
enum class PointParticleAccelerationTimeBasis : uint32
{
    ParticleLife = 0,
    EmitterNormalizedTime = 1,
};

// VelocityOverLife 배율을 따로 줄 수 있는 속도 성분
enum class PointParticleVelocityScaleChannel : uint32
{
    InitialVelocity = 0,
    InitialRadialVelocity = 1,
    VelocityCone = 2,
    SourceMotionVelocity = 3,
    AccelerationIntegratedVelocity = 4,
};

// 속도, 가속, 감쇠 모듈의 값을 합친 것. compute shader가 파티클을 갱신할 때 쓴다
struct PointParticleMotionDesc
{
    // *InWorldSpace : true면 이미터 방향으로 돌리지 않고 월드 기준 값으로 쓴다
    bool enabled{ false };                           // 이동 모듈이 하나라도 있으면 true
    bool initialVelocityEnabled{ false };
    bool initialVelocityInWorldSpace{ false };
    bool initialRadialVelocityEnabled{ false };
    bool initialRadialVelocityInWorldSpace{ false }; // true면 radialPivot을 월드 offset으로 본다
    bool velocityConeEnabled{ false };
    bool velocityConeInWorldSpace{ false };
    bool sourceMotionVelocityEnabled{ false };
    bool accelerationInWorldSpace{ true };
    Vec3 initialVelocityMin{ 0.f, 0.f, 0.f };
    Vec3 initialVelocityMax{ 0.f, 0.f, 0.f };
    Vec3 radialPivot{ 0.f, 0.f, 0.f };               // InitialRadialVelocity의 방사 방향 기준점
    Vec2 radialSpeed{ 0.f, 0.f };                    // 속력 범위. x가 최소, y가 최대
    Vec3 velocityConeAxis{ 0.f, 1.f, 0.f };          // 원뿔의 중심축
    float velocityConeAngleDegrees{ 30.f };          // 중심축에서 잰 반각(도)
    Vec2 velocityConeSpeed{ 0.f, 0.f };              // 속력 범위
    PointParticleSourceMotionVelocityDirectionMode sourceMotionVelocityDirectionMode{
        PointParticleSourceMotionVelocityDirectionMode::TrailTangent
    };
    Vec2 sourceMotionVelocitySpeed{ 0.f, 0.f };          // 속력 범위
    float sourceMotionVelocitySourceSpeedScale{ 0.f };   // 대상의 속력에 이 배율을 곱해 더한다
    float sourceMotionVelocitySpreadAngleDegrees{ 0.f }; // 방향을 흩뜨리는 반각(도)
    PointParticleInitialRadialVelocityCenterDirectionMode initialRadialVelocityCenterDirectionMode{
        PointParticleInitialRadialVelocityCenterDirectionMode::RandomUpward
    };
    Vec3 accelerationMin{ 0.f, 0.f, 0.f };
    Vec3 accelerationMax{ 0.f, 0.f, 0.f };
    PointParticleAccelerationTimeBasis accelerationTimeBasis{
        PointParticleAccelerationTimeBasis::ParticleLife
    };
    bool accelerationCurveEnabled{ false }; // true면 가속도를 커브로 계산한다
    uint32 accelerationCurveKeyCount{ 2 };

#pragma region accelerationCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
    Vec4 accelerationCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 accelerationCurveTimesBlock1{};
    Vec4 accelerationCurveValuesX{ 0.f, 0.f, 0.f, 0.f };
    Vec4 accelerationCurveValuesXBlock1{};
    Vec4 accelerationCurveValuesY{ 0.f, 0.f, 0.f, 0.f };
    Vec4 accelerationCurveValuesYBlock1{};
    Vec4 accelerationCurveValuesZ{ 0.f, 0.f, 0.f, 0.f };
    Vec4 accelerationCurveValuesZBlock1{};
    Vec4 accelerationCurveArriveTangentsX{};
    Vec4 accelerationCurveArriveTangentsXBlock1{};
    Vec4 accelerationCurveLeaveTangentsX{};
    Vec4 accelerationCurveLeaveTangentsXBlock1{};
    Vec4 accelerationCurveArriveTangentsY{};
    Vec4 accelerationCurveArriveTangentsYBlock1{};
    Vec4 accelerationCurveLeaveTangentsY{};
    Vec4 accelerationCurveLeaveTangentsYBlock1{};
    Vec4 accelerationCurveArriveTangentsZ{};
    Vec4 accelerationCurveArriveTangentsZBlock1{};
    Vec4 accelerationCurveLeaveTangentsZ{};
    Vec4 accelerationCurveLeaveTangentsZBlock1{};
    Vec4 accelerationCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 accelerationCurveModesBlock1{};
#pragma endregion
    Vec2 drag{ 0.f, 0.f };                // 감쇠 범위
    Vec2 velocityScaleByLife{ 1.f, 1.f }; // 커브를 쓰지 않을 때의 수명 시작, 끝 배율
    uint32 velocityScaleByLifeCurveKeyCount{ 2 };

#pragma region velocityScaleByLifeCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
    Vec4 velocityScaleByLifeCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 velocityScaleByLifeCurveTimesBlock1{};
    Vec4 velocityScaleByLifeCurveValues{ 1.f, 1.f, 0.f, 0.f };
    Vec4 velocityScaleByLifeCurveValuesBlock1{};
    Vec4 velocityScaleByLifeCurveArriveTangents{};
    Vec4 velocityScaleByLifeCurveArriveTangentsBlock1{};
    Vec4 velocityScaleByLifeCurveLeaveTangents{};
    Vec4 velocityScaleByLifeCurveLeaveTangentsBlock1{};
    Vec4 velocityScaleByLifeCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 velocityScaleByLifeCurveModesBlock1{};
#pragma endregion
    PointParticleRandomSeedRuntimeDesc initialVelocitySeed{};
    PointParticleRandomSeedRuntimeDesc initialRadialVelocitySeed{};
    PointParticleRandomSeedRuntimeDesc velocityConeSeed{};
    PointParticleRandomSeedRuntimeDesc sourceMotionVelocitySeed{};
    PointParticleRandomSeedRuntimeDesc accelerationSeed{};
    PointParticleRandomSeedRuntimeDesc dragSeed{};
    // *ScaleByLife : 속도 성분마다 따로 주는 VelocityOverLife 배율
    PointParticleFloatCurveRuntimeDesc initialVelocityScaleByLife{};
    PointParticleFloatCurveRuntimeDesc initialRadialVelocityScaleByLife{};
    PointParticleFloatCurveRuntimeDesc velocityConeScaleByLife{};
    PointParticleFloatCurveRuntimeDesc sourceMotionVelocityScaleByLife{};
    PointParticleFloatCurveRuntimeDesc accelerationIntegratedVelocityScaleByLife{};
};

// 회전 모듈(InitialRotation, RotationOverLife, InitialRotationRate, RotationRateScaleByLife)의 값을 합친 것
struct PointParticleRotationDesc
{
    bool enabled{ false };                       // 회전 모듈이 하나라도 있으면 true
    Vec2 initialRotationDegrees{ 0.f, 0.f };     // 태어날 때의 각도 범위(도)
    Vec2 rotationOverLifeDegrees{ 0.f, 0.f };    // 커브를 쓰지 않을 때 수명 시작, 끝에 더하는 각도(도)
    Vec2 initialRotationRateDegrees{ 0.f, 0.f }; // 초당 회전 속도 범위(도)
    Vec2 rotationRateScaleByLife{ 1.f, 1.f };    // 회전 속도에 곱하는 수명 시작, 끝 배율
    uint32 rotationOverLifeCurveKeyCount{ 2 };

#pragma region rotationOverLifeCurve* / rotationRateScaleByLifeCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키). rotationOverLifeCurveValues의 단위는 도
    Vec4 rotationOverLifeCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 rotationOverLifeCurveTimesBlock1{};
    Vec4 rotationOverLifeCurveValues{ 0.f, 0.f, 0.f, 0.f };
    Vec4 rotationOverLifeCurveValuesBlock1{};
    Vec4 rotationOverLifeCurveArriveTangents{};
    Vec4 rotationOverLifeCurveArriveTangentsBlock1{};
    Vec4 rotationOverLifeCurveLeaveTangents{};
    Vec4 rotationOverLifeCurveLeaveTangentsBlock1{};
    Vec4 rotationOverLifeCurveModes{ 1.f, 1.f, 0.f, 0.f };        // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 rotationOverLifeCurveModesBlock1{};
    uint32 rotationRateScaleByLifeCurveKeyCount{ 2 };
    Vec4 rotationRateScaleByLifeCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 rotationRateScaleByLifeCurveTimesBlock1{};
    Vec4 rotationRateScaleByLifeCurveValues{ 1.f, 1.f, 0.f, 0.f };
    Vec4 rotationRateScaleByLifeCurveValuesBlock1{};
    Vec4 rotationRateScaleByLifeCurveArriveTangents{};
    Vec4 rotationRateScaleByLifeCurveArriveTangentsBlock1{};
    Vec4 rotationRateScaleByLifeCurveLeaveTangents{};
    Vec4 rotationRateScaleByLifeCurveLeaveTangentsBlock1{};
    Vec4 rotationRateScaleByLifeCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 rotationRateScaleByLifeCurveModesBlock1{};
#pragma endregion
    PointParticleRandomSeedRuntimeDesc initialRotationSeed{};
    PointParticleRandomSeedRuntimeDesc initialRotationRateSeed{};
};

// Spawn 모듈의 burst 항목 하나
struct PointParticleBurstDesc
{
    float time{ 0.f };   // 이미터 재생 시간으로 이 시점(초)에 만든다
    uint32 count{ 16u }; // 한꺼번에 만들 파티클 수
};

// Spawn 모듈의 값. 연속 생성과 burst 생성 규칙
struct PointParticleSpawnDesc
{
    bool processSpawnRate{ true };                            // false면 연속 생성을 하지 않는다
    float spawnRate{ 10.f };                                  // 초당 만들 파티클 수
    Vec2 spawnRateRange{ 10.f, 10.f };                        // 루프를 시작할 때 이 범위에서 spawnRate를 뽑는다
    PointParticleRandomSeedRuntimeDesc spawnRateSeed{};
    float spawnRateScale{ 1.f };                              // spawnRate에 곱한다
    Vec2 spawnRateScaleRange{ 1.f, 1.f };                     // 루프를 시작할 때 이 범위에서 배율을 뽑는다
    PointParticleRandomSeedRuntimeDesc spawnRateScaleSeed{};
    bool processBurstList{ true };                            // false면 burst를 하지 않는다
    vector<PointParticleBurstDesc> bursts{};
    float burstScale{ 1.f };                                  // burst 개수에 곱한다
    Vec2 burstScaleRange{ 1.f, 1.f };                         // burst할 때마다 이 범위에서 배율을 뽑는다
    PointParticleRandomSeedRuntimeDesc burstScaleSeed{};
    uint32 maxActiveCount{ 64u };                             // 동시에 살아 있을 수 있는 파티클 수 상한
    PointParticleFloatCurveRuntimeDesc spawnRateCurve{};      // 루프 진행률을 가로축으로 하는 커브
    PointParticleFloatCurveRuntimeDesc spawnRateScaleCurve{}; // 루프 진행률을 가로축으로 하는 커브
    PointParticleFloatCurveRuntimeDesc burstScaleCurve{};     // burst 시점을 가로축으로 하는 커브
};

// InitialLocation 모듈의 값. 상자 범위에서 시작 위치를 뽑는다
struct PointParticleInitialLocationDesc
{
    bool enabled{ false };
    Vec3 minOffset{ -0.5f, -0.5f, -0.5f }; // 이미터 중심 기준 offset 범위
    Vec3 maxOffset{ 0.5f, 0.5f, 0.5f };
};

// SphereLocation이 위치를 뽑는 영역
enum class PointParticleSphereLocationMode : uint32
{
    Volume = 0,  // 구 안쪽
    Surface = 1, // 구 표면
};

// 구 표면에서 위치를 고르는 방식
enum class PointParticleSphereLocationPlacementMode : uint32
{
    Random = 0,
    EvenByParticleIndex = 1, // 파티클 번호에 따라 고르게 나눈다
};

// SphereLocation 모듈의 값
struct PointParticleSphereLocationDesc
{
    bool enabled{ false };
    Vec3 offset{ 0.f, 0.f, 0.f };                           // 이미터 중심 기준 구 중심
    float radius{ 1.f };                                    // 0 이하면 아무 일도 하지 않는다
    PointParticleSphereLocationMode mode{
        PointParticleSphereLocationMode::Volume };
    PointParticleSphereLocationPlacementMode placementMode{
        PointParticleSphereLocationPlacementMode::Random }; // Surface일 때만 쓴다
};

// PlaneRadialLocation이 위치를 뽑는 평면. 이미터 로컬 기준
enum class PointParticlePlaneRadialLocationPlane : uint32
{
    XY = 0,
    XZ = 1,
    YZ = 2,
    CameraFacing = 3,
};

// 평면 위에서 위치를 뽑는 모양
enum class PointParticlePlaneRadialLocationShape : uint32
{
    Rectangle = 0,
    Disc = 1,
    Ring = 2,
    Arc = 3,
};

// 각도를 고르는 방식
enum class PointParticlePlaneRadialLocationPlacementMode : uint32
{
    Random = 0,
    EvenByParticleIndex = 1, // 파티클 번호에 따라 고르게 나눈다
};

// PlaneRadialLocation 모듈의 값
struct PointParticlePlaneRadialLocationDesc
{
    bool enabled{ false };
    PointParticlePlaneRadialLocationPlane plane{
        PointParticlePlaneRadialLocationPlane::XY };
    PointParticlePlaneRadialLocationShape shape{
        PointParticlePlaneRadialLocationShape::Disc };
    PointParticlePlaneRadialLocationPlacementMode placementMode{
        PointParticlePlaneRadialLocationPlacementMode::Random };
    Vec3 offset{ 0.f, 0.f, 0.f };         // 이미터 중심 기준 offset
    Vec2 uRange{ -0.5f, 0.5f };           // Rectangle에서 쓰는 U축 범위
    Vec2 vRange{ -0.5f, 0.5f };           // Rectangle에서 쓰는 V축 범위
    Vec2 radiusRange{ 0.f, 1.f };         // Disc, Ring, Arc에서 쓰는 반지름 범위
    Vec2 angleDegreesRange{ 0.f, 360.f }; // Disc, Ring, Arc에서 쓰는 각도 범위(도)
    PointParticleRandomSeedRuntimeDesc uSeed{};
    PointParticleRandomSeedRuntimeDesc vSeed{};
    PointParticleRandomSeedRuntimeDesc radiusSeed{};
    PointParticleRandomSeedRuntimeDesc angleDegreesSeed{};
    float thickness{ 0.f };               // 평면 normal 방향 두께. 0이면 평면에 붙는다
};

// CylinderLocation에서 원통의 길이 방향으로 쓸 이미터 로컬 축
enum class PointParticleCylinderLocationAxis : uint32
{
    LocalX = 0,
    LocalY = 1,
    LocalLook = 2,
};

// 원통에서 위치를 뽑는 영역
enum class PointParticleCylinderLocationMode : uint32
{
    SideSurface = 0, // 옆면
    Volume = 1,      // 안쪽 전체
};

// 원둘레 각도를 고르는 방식
enum class PointParticleCylinderLocationPlacementMode : uint32
{
    Random = 0,
    EvenByParticleIndex = 1, // 파티클 번호에 따라 고르게 나눈다
};

// CylinderLocation 모듈의 값
struct PointParticleCylinderLocationDesc
{
    bool enabled{ false };
    PointParticleCylinderLocationAxis axis{
        PointParticleCylinderLocationAxis::LocalLook };
    PointParticleCylinderLocationMode mode{
        PointParticleCylinderLocationMode::SideSurface };
    PointParticleCylinderLocationPlacementMode placementMode{
        PointParticleCylinderLocationPlacementMode::Random };
    Vec3 offset{ 0.f, 0.f, 0.f };         // 이미터 중심 기준 원통 중심
    Vec2 radiusRange{ 0.f, 1.f };         // 반지름 범위. SideSurface에서는 껍질 두께가 된다
    Vec2 heightRange{ -0.5f, 0.5f };      // 길이 방향 위치 범위
    Vec2 angleDegreesRange{ 0.f, 360.f }; // 원둘레 각도 범위(도)
    PointParticleRandomSeedRuntimeDesc radiusSeed{};
    PointParticleRandomSeedRuntimeDesc heightSeed{};
    PointParticleRandomSeedRuntimeDesc angleDegreesSeed{};
};

// CylinderOrientation이 파티클을 향하게 할 방향
enum class PointParticleCylinderOrientationMode : uint32
{
    None = 0,
    FaceRadialOut = 1,
    FaceRadialIn = 2,
    FaceTangentCW = 3,
    FaceTangentCCW = 4,
    FaceCylinderAxisPositive = 5,
    FaceCylinderAxisNegative = 6,
};

// 방향 모듈을 스프라이트와 메시 중 어디에 적용할지
enum class PointParticlePlaneRadialOrientationTargetKind : uint32
{
    Auto = 0,
    Sprite2D = 1,
    Mesh3D = 2,
};

// PlaneRadialOrientation이 파티클을 향하게 할 방향
enum class PointParticlePlaneRadialOrientationMode : uint32
{
    None = 0,
    FaceRadialOut = 1,
    FaceRadialIn = 2,
    FaceTangentCW = 3,
    FaceTangentCCW = 4,
    FacePlaneNormal = 5,
};

// 메시의 로컬 축을 가리키는 값
enum class PointParticlePlaneRadialOrientationAxis : uint32
{
    PositiveX = 0,
    NegativeX = 1,
    PositiveY = 2,
    NegativeY = 3,
    PositiveZ = 4,
    NegativeZ = 5,
};

// PlaneRadialOrientation 모듈의 값. 중심에서 바깥으로 뻗는 방향을 기준으로 처음 방향을 정한다
struct PointParticlePlaneRadialOrientationDesc
{
    bool enabled{ false };
    PointParticlePlaneRadialOrientationTargetKind targetKind{
        PointParticlePlaneRadialOrientationTargetKind::Auto };
    PointParticlePlaneRadialOrientationMode orientationMode{
        PointParticlePlaneRadialOrientationMode::None };
    PointParticlePlaneRadialOrientationAxis meshForwardAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveZ }; // 메시의 앞으로 볼 축
    PointParticlePlaneRadialOrientationAxis meshUpAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveY }; // 메시의 위로 볼 축
    float tiltDegrees{ 0.f };                                 // 기준 방향에서 더 기울이는 각도
    float rollOffsetDegrees{ 0.f };                           // 마지막에 더하는 roll 각도
};

// SphereRadialOrientation이 메시를 향하게 할 방향
enum class PointParticleSphereRadialOrientationMode : uint32
{
    None = 0,
    FaceRadialOut = 1,
    FaceRadialIn = 2,
};

// SphereRadialOrientation 모듈의 값. 구 중심에서 바깥으로 뻗는 방향을 기준으로 메시의 처음 방향을 정한다
struct PointParticleSphereRadialOrientationDesc
{
    bool enabled{ false };
    PointParticleSphereRadialOrientationMode orientationMode{
        PointParticleSphereRadialOrientationMode::None };
    PointParticlePlaneRadialOrientationAxis meshForwardAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveZ }; // 메시의 앞으로 볼 축
    PointParticlePlaneRadialOrientationAxis meshUpAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveY }; // 메시의 위로 볼 축
    float tiltDegrees{ 0.f };                                 // 기준 방향에서 더 기울이는 각도
    float rollOffsetDegrees{ 0.f };                           // 마지막에 더하는 roll 각도
};

// CylinderOrientation 모듈의 값. 원통 위 위치를 기준으로 처음 방향을 정한다
struct PointParticleCylinderOrientationDesc
{
    bool enabled{ false };
    PointParticlePlaneRadialOrientationTargetKind targetKind{
        PointParticlePlaneRadialOrientationTargetKind::Auto };
    PointParticleCylinderOrientationMode orientationMode{
        PointParticleCylinderOrientationMode::None };
    bool followOrbitOverLife{ false };                        // true면 OrbitOverLife로 도는 만큼 스프라이트 방향도 함께 돌린다
    PointParticlePlaneRadialOrientationAxis meshForwardAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveZ }; // 메시의 앞으로 볼 축
    PointParticlePlaneRadialOrientationAxis meshUpAxis{
        PointParticlePlaneRadialOrientationAxis::PositiveY }; // 메시의 위로 볼 축
    float tiltDegrees{ 0.f };                                 // 기준 방향에서 더 기울이는 각도
    float rollOffsetDegrees{ 0.f };                           // 마지막에 더하는 roll 각도
};

// OrbitOverLife가 위치를 돌리는 평면. 이미터 로컬 기준
enum class EffectOrbitPlane : uint32
{
    XY = 0,
    XZ = 1,
    YZ = 2,
};

// OrbitOverLife 모듈의 값. 수명에 따라 파티클 위치를 이미터 중심 둘레로 돌린다
struct EffectOrbitOverLifeRuntimeDesc
{
    bool enabled{ false };
    EffectOrbitPlane plane{ EffectOrbitPlane::XY };
    Vec2 angleDegreesOverLife{ 0.f, 0.f }; // 커브를 쓰지 않을 때 수명 시작, 끝의 누적 각도(도)
    uint32 angleCurveKeyCount{ 2 };

#pragma region angleCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키). Values의 단위는 도
    Vec4 angleCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 angleCurveTimesBlock1{};
    Vec4 angleCurveValues{ 0.f, 0.f, 0.f, 0.f };
    Vec4 angleCurveValuesBlock1{};
    Vec4 angleCurveArriveTangents{};
    Vec4 angleCurveArriveTangentsBlock1{};
    Vec4 angleCurveLeaveTangents{};
    Vec4 angleCurveLeaveTangentsBlock1{};
    Vec4 angleCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 angleCurveModesBlock1{};
#pragma endregion
    Vec2 radiusScaleOverLife{ 1.f, 1.f }; // 커브를 쓰지 않을 때 수명 시작, 끝의 반지름 배율
    uint32 radiusScaleCurveKeyCount{ 2 };

#pragma region radiusScaleCurve*
    // 키를 Vec4 두 개에 나눠 담는다. 기본 필드가 키 0~3, *Block1이 키 4~7 (최대 8키)
    Vec4 radiusScaleCurveTimes{ 0.f, 1.f, 0.f, 0.f };
    Vec4 radiusScaleCurveTimesBlock1{};
    Vec4 radiusScaleCurveValues{ 1.f, 1.f, 0.f, 0.f };
    Vec4 radiusScaleCurveValuesBlock1{};
    Vec4 radiusScaleCurveArriveTangents{};
    Vec4 radiusScaleCurveArriveTangentsBlock1{};
    Vec4 radiusScaleCurveLeaveTangents{};
    Vec4 radiusScaleCurveLeaveTangentsBlock1{};
    Vec4 radiusScaleCurveModes{ 1.f, 1.f, 0.f, 0.f }; // 키별 보간 방식. 0 Constant, 1 Linear, 2 CurveAutoClamped
    Vec4 radiusScaleCurveModesBlock1{};
#pragma endregion
};

// 인스턴스 버퍼를 만들 때 공통으로 쓰는 값
struct InstanceSpawnDesc
{
    uint32 instanceCount{};
    Vec3 center{}; // 스폰 영역 중심
    Vec3 range{}; // 스폰 영역 크기
};

// VIBufferCom_ComputePointParticle을 만들 때 넘기는 값. compute shader의 상수 버퍼로 옮겨진다
struct ComputePointParticleDesc : public InstanceSpawnDesc
{
    Vec2 sizeMin{ 0.12f, 0.12f };                       // 가로, 세로 크기 하한
    Vec2 sizeMax{ 0.28f, 0.28f };                       // 가로, 세로 크기 상한
    PointParticleRandomSeedRuntimeDesc initialSizeSeed{};
    Vec2 lifeTime{};                                    // 수명 범위(초)
    PointParticleFloatCurveRuntimeDesc lifetimeCurve{}; // 수명을 커브로 정할 때 쓴다
    Vec4 startColorMin{ 1.f, 1.f, 1.f, 1.f };
    Vec4 startColorMax{ 1.f, 1.f, 1.f, 1.f };
    PointParticleRandomSeedRuntimeDesc initialColorSeed{};
    PointParticleRandomSeedRuntimeDesc initialAlphaSeed{};
    Vec4 endColorMin{ 1.f, 1.f, 1.f, 1.f };
    Vec4 endColorMax{ 1.f, 1.f, 1.f, 1.f };
    PointParticleRandomSeedRuntimeDesc colorOverLifeSeed{};
    PointParticleRandomSeedRuntimeDesc alphaOverLifeSeed{};
    PointParticleColorOverLifeCurveDesc colorOverLifeCurve{};
    Vec4 coreColorRgbParticleLifeUniformParams{};       // x: 켜짐 여부
    Vec4 coreColorRgbParticleLifeUniformMin{ 1.f, 0.85f, 0.45f, 0.f };
    Vec4 coreColorRgbParticleLifeUniformMax{ 1.f, 0.85f, 0.45f, 0.f };
    XMUINT4 coreColorRgbParticleLifeUniformSeed{};      // x: 이펙트 재생 seed까지 반영한 seed
    uint32 subUVRows{ 1 };                              // flipbook 행 수
    uint32 subUVCols{ 1 };                              // flipbook 열 수
    PointParticleSubUVFrameOverLifeDesc subUVFrameOverLife{};
    PointParticleSizeByLifeDesc sizeByLife{};
    PointParticleMotionDesc motion{};
    float playbackDuration{ 1.f };                      // 이미터 재생 시간을 가로축으로 하는 커브에 쓰는 루프 길이(초)
    EffectOrbitOverLifeRuntimeDesc orbitOverLife{};
    PointParticleRotationDesc rotation{};
    PointParticleSpriteTiltDesc spriteTilt{};
    PointParticleSpawnDesc spawn{};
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
    // emitterRight, emitterUp, emitterLook : 이미터 로컬 축의 월드 방향
    Vec3 emitterRight{ 1.f, 0.f, 0.f };
    Vec3 emitterUp{ 0.f, 1.f, 0.f };
    Vec3 emitterLook{ 0.f, 0.f, 1.f };
    uint32 effectPlaybackSeed{ 0 };      // 이펙트를 재생할 때마다 바뀌는 seed
    bool useMaxDrawCount{ false };       // true면 그리는 개수만 따로 제한한다
    uint32 maxDrawCount{ 0 };            // 0이면 instanceCount까지 그린다
    PointParticleDrawMode drawMode{
        PointParticleDrawMode::DrawIndexedInstancedIndirect };
    uint32 computeShaderLevelIndex{};    // compute shader 프로토타입을 등록한 level 번호
    wstring computeShaderPrototypeTag{}; // 인스턴스 데이터를 갱신할 compute shader의 프로토타입 태그
};

NS_END
