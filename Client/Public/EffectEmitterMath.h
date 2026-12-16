#pragma once

#include "Client_Defines.h"
#include "EffectRuntime_Types.h"
#include "TransformCom.h"

// 여러 이미터가 함께 쓰는 계산 함수 모음. 상태를 갖지 않는다
namespace Client::EmitterMath
{
// SubUV 애니메이션이 도는 프레임 구간
struct SubUVFrameRange
{
    uint32 startFrame{};
    uint32 frameCount{ 1u }; // 텍스처의 전체 프레임 수
    uint32 rangeCount{ 1u }; // 구간에 든 프레임 수
};

inline SubUVFrameRange Resolve_SubUVFrameRange(uint32 startFrame, uint32 endFrame, uint32 frameCount)
{
    const uint32 safeFrameCount = max(1u, frameCount);
    const uint32 lastFrame = safeFrameCount - 1u;
    const uint32 clampedStart = min(startFrame, lastFrame);
    const uint32 clampedEnd = min(endFrame, lastFrame);
    const uint32 rangeCount =
        clampedEnd >= clampedStart
        ? clampedEnd - clampedStart + 1u
        : safeFrameCount - clampedStart + clampedEnd + 1u;
    return SubUVFrameRange{ clampedStart, safeFrameCount, max(1u, rangeCount) };
}

inline uint32 Resolve_SubUVFrameInRange(const SubUVFrameRange& range, uint32 frameOffset)
{
    return (range.startFrame + min(frameOffset, range.rangeCount - 1u)) % range.frameCount;
}

inline uint32 Resolve_SubUVPlaybackOffset(const SubUVFrameRange& range, uint32 frameOffset, uint32 phaseOffset, bool loop)
{
    const uint32 offset = frameOffset + phaseOffset;
    return loop ? offset % range.rangeCount : min(offset, range.rangeCount - 1u);
}

inline Vec4 Resolve_SubUVRect(uint32 frameIndex, uint32 rows, uint32 cols)
{
    const uint32 safeRows = max(1u, rows);
    const uint32 safeCols = max(1u, cols);
    const uint32 clampedFrameIndex = min(frameIndex, safeRows * safeCols - 1u);
    const uint32 row = clampedFrameIndex / safeCols;
    const uint32 col = clampedFrameIndex % safeCols;
    const float invCols = 1.f / static_cast<float>(safeCols);
    const float invRows = 1.f / static_cast<float>(safeRows);
    const float u0 = static_cast<float>(col) * invCols;
    const float v0 = static_cast<float>(row) * invRows;
    return Vec4{ u0, v0, u0 + invCols, v0 + invRows };
}

inline Vec3 Catmull_Rom(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float ratio)
{
    const float t2 = ratio * ratio;
    const float t3 = t2 * ratio;

    return (p1 * 2.f
            + (p2 - p0) * ratio
            + (p0 * 2.f - p1 * 5.f + p2 * 4.f - p3) * t2
            + (p1 * 3.f - p0 - p2 * 3.f + p3) * t3)
           * 0.5f;
}

inline Vec4 Average_Color(const Vec4& minColor, const Vec4& maxColor)
{
    return Vec4{
        (minColor.x + maxColor.x) * 0.5f,
        (minColor.y + maxColor.y) * 0.5f,
        (minColor.z + maxColor.z) * 0.5f,
        (minColor.w + maxColor.w) * 0.5f
    };
}

inline float Read_Vec4Component(const Vec4& values, uint32 index)
{
    switch (index)
    {
    case 0:
        return values.x;
    case 1:
        return values.y;
    case 2:
        return values.z;
    case 3:
        return values.w;
    default:
        return values.x;
    }
}

inline float Read_Vec4Component(const Vec4& valuesBlock0, const Vec4& valuesBlock1, uint32 index)
{
    if (index < 4u)
        return Read_Vec4Component(valuesBlock0, index);

    return Read_Vec4Component(valuesBlock1, index - 4u);
}

inline float Evaluate_Curve(
    float phase,
    const Vec4& times,
    const Vec4& timesBlock1,
    const Vec4& values,
    const Vec4& valuesBlock1,
    const Vec4& arriveTangents,
    const Vec4& arriveTangentsBlock1,
    const Vec4& leaveTangents,
    const Vec4& leaveTangentsBlock1,
    const Vec4& modes,
    const Vec4& modesBlock1,
    uint32 keyCount,
    float fallbackValue)
{
    const uint32 clampedKeyCount = max(1u, min(::Engine::kEffectDistributionCurveMaxKeys, keyCount));
    if (clampedKeyCount == 1u || phase <= Read_Vec4Component(times, timesBlock1, 0u))
        return Read_Vec4Component(values, valuesBlock1, 0u);

    for (uint32 index = 1u; index < clampedKeyCount; ++index)
    {
        const float rightTime = Read_Vec4Component(times, timesBlock1, index);
        if (phase > rightTime)
            continue;

        const float leftTime = Read_Vec4Component(times, timesBlock1, index - 1u);
        const float leftValue = Read_Vec4Component(values, valuesBlock1, index - 1u);
        const float rightValue = Read_Vec4Component(values, valuesBlock1, index);
        const float mode = Read_Vec4Component(modes, modesBlock1, index - 1u);
        const float width = max(0.0001f, rightTime - leftTime);
        const float ratio = clamp((phase - leftTime) / width, 0.f, 1.f);

        if (mode < 0.5f)
            return leftValue;

        if (mode >= 1.5f)
        {
            // 두 키의 값과 접선으로 만드는 3차 Hermite 보간
            const float t2 = ratio * ratio;
            const float t3 = t2 * ratio;
            const float leftLeave = Read_Vec4Component(leaveTangents, leaveTangentsBlock1, index - 1u) * width;
            const float rightArrive = Read_Vec4Component(arriveTangents, arriveTangentsBlock1, index) * width;
            return
                (2.f * t3 - 3.f * t2 + 1.f) * leftValue +
                (t3 - 2.f * t2 + ratio) * leftLeave +
                (-2.f * t3 + 3.f * t2) * rightValue +
                (t3 - t2) * rightArrive;
        }

        return lerp(leftValue, rightValue, ratio);
    }

    return phase > Read_Vec4Component(times, timesBlock1, clampedKeyCount - 1u)
           ? Read_Vec4Component(values, valuesBlock1, clampedKeyCount - 1u)
           : fallbackValue;
}

inline float Evaluate_FloatCurve(const PointParticleFloatCurveRuntimeDesc& curve, float phase, float fallbackValue)
{
    if (!curve.enabled)
        return fallbackValue;

    return Evaluate_Curve(
        clamp(phase, 0.f, 1.f),
        curve.curveKeyTimes,
        curve.curveKeyTimesBlock1,
        curve.curveKeyValues,
        curve.curveKeyValuesBlock1,
        curve.curveKeyArriveTangents,
        curve.curveKeyArriveTangentsBlock1,
        curve.curveKeyLeaveTangents,
        curve.curveKeyLeaveTangentsBlock1,
        curve.curveKeyModes,
        curve.curveKeyModesBlock1,
        curve.curveKeyCount,
        fallbackValue
    );
}

inline Vec3 Resolve_WorldScale(const Shared<TransformCom>& transform)
{
    if (transform == nullptr)
        return Vec3::One;

    Vec3 scale = Vec3::One;
    Quat rotation = Quat::Identity;
    Vec3 translation = Vec3::Zero;
    Matrix worldMatrix = transform->Get_WorldMatrix();
    if (!worldMatrix.Decompose(scale, rotation, translation))
        return Vec3::One;

    return Vec3{
        max(0.0001f, fabsf(scale.x)),
        max(0.0001f, fabsf(scale.y)),
        max(0.0001f, fabsf(scale.z))
    };
}

inline Vec3 Scale_Vector3(const Vec3& value, const Vec3& scale)
{
    return Vec3{ value.x * scale.x, value.y * scale.y, value.z * scale.z };
}

inline Vec2 Scale_Vector2(const Vec2& value, const Vec2& scale)
{
    return Vec2{ value.x * scale.x, value.y * scale.y };
}

inline Vec2 Resolve_PlaneScale(PointParticlePlaneRadialLocationPlane plane, const Vec3& scale)
{
    switch (plane)
    {
    case PointParticlePlaneRadialLocationPlane::XZ:
        return Vec2{ scale.x, scale.z };
    case PointParticlePlaneRadialLocationPlane::YZ:
        return Vec2{ scale.y, scale.z };
    case PointParticlePlaneRadialLocationPlane::CameraFacing:
    case PointParticlePlaneRadialLocationPlane::XY:
    default:
        return Vec2{ scale.x, scale.y };
    }
}

inline Vec2 Resolve_CylinderScale(PointParticleCylinderLocationAxis axis, const Vec3& scale)
{
    switch (axis)
    {
    case PointParticleCylinderLocationAxis::LocalX:
        return Vec2{ max(scale.y, scale.z), scale.x };
    case PointParticleCylinderLocationAxis::LocalY:
        return Vec2{ max(scale.x, scale.z), scale.y };
    case PointParticleCylinderLocationAxis::LocalLook:
    default:
        return Vec2{ max(scale.x, scale.y), scale.z };
    }
}
}
