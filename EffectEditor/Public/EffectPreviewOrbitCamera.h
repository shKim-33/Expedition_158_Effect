#pragma once

NS_BEGIN(EffectEditor)

// pivot을 중심으로 도는 카메라의 상태. 부르는 쪽이 갖고 있고 EffectPreviewOrbitCamera 함수로 바꾼다
struct EffectPreviewOrbitCameraState
{
    Vec3 pivot{ Vec3::Zero };
    float distance{ 4.2f };    // pivot에서 카메라까지 거리
    float yawDegrees{ 0.f };
    float pitchDegrees{ 0.f }; // Orbit()에서 -89~89도로 자른다
};

// Build_Frame()이 상태로부터 계산한 카메라 위치와 행렬
struct EffectPreviewOrbitCameraFrame
{
    Vec3 eye{ Vec3::Zero };
    Vec3 right{ Vec3::Right };       // 수평 오른쪽 방향. Pan()에 넘긴다
    Matrix view{ Matrix::Identity };
    Matrix proj{ Matrix::Identity };
};

// 미리보기 화면용 궤도 카메라 계산. 상태를 갖지 않는 정적 함수만 있다
// EffectEditorCamera와 머티리얼 미리보기가 같이 쓴다
class EffectPreviewOrbitCamera final
{
public:
    static void Reset(
        EffectPreviewOrbitCameraState& state,
        const Vec3& pivot,
        float distance,
        float yawDegrees,
        float pitchDegrees);

    static void Orbit(
        EffectPreviewOrbitCameraState& state,
        const Vec2& mouseDelta,
        float mouseSensor);

    static void Pan(
        EffectPreviewOrbitCameraState& state,
        const Vec2& mouseDelta,
        const Vec3& right,
        const Vec3& up,
        float panScale);

    static void Dolly(
        EffectPreviewOrbitCameraState& state,
        float delta,
        float dollyScale,
        float minDistance,
        float maxDistance);

    static EffectPreviewOrbitCameraFrame Build_Frame(
        const EffectPreviewOrbitCameraState& state,
        float aspect,
        float fovYRadians,
        float nearPlane,
        float farPlane);
};

NS_END
