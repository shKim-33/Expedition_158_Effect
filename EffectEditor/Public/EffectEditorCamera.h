#pragma once

#include "Camera.h"
#include "EffectPreviewOrbitCamera.h"

NS_BEGIN(EffectEditor)

// 에디터 씬 뷰의 미리보기 카메라. pivot을 중심으로 도는 조작과 자유 비행을 함께 지원한다
// Alt+왼쪽 드래그로 돌리고, Alt+가운데 드래그로 옮기고, Alt+오른쪽 드래그나 오른쪽+휠로 당기거나 민다. 오른쪽 드래그만 하면 WASD 자유 비행이다
class EffectEditorCamera final : public Camera
{
public:
    struct EffectEditorCameraDesc final : public CAMERA_DESC
    {
        Vec3 pivot{ Vec3::Zero };
        float distance{ 0.f };    // 0에 가까우면 eye와 pivot 사이 거리를 쓴다
    };

public:
    EffectEditorCamera(const ComPtr<Device>& device, const ComPtr<Context>& context);
    EffectEditorCamera(const EffectEditorCamera& prototype);
    ~EffectEditorCamera() override;

public:
    HRESULT Initialize_Prototype() override;
    HRESULT Initialize(void* arg) override;
    void BeginPlay() override;
    void Priority_Update(float timeDelta) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    void Request_Focus(const Vec3& pivot);
    const Vec3& Get_Pivot() const { return _orbitState.pivot; }

private:
    Vec3 _targetPivot{ Vec3::Zero };
    float _focusSpeed{ 10.f };
    bool _hasPendingFocus{ false };

private:
    EffectPreviewOrbitCameraState _orbitState{};

private:
    Vec3 _homePivot{ Vec3::Zero };
    float _homeDistance{ 0.f };
    float _homeYaw{ 0.f };
    float _homePitch{ 0.f };
    bool _hasPendingHome{ false };

private:
    void Sync_PivotFromCurrentView();

private:
    void Start_HomeTransition();

private:
    void Update_CameraTransform();

public:
    static Shared<EffectEditorCamera> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
