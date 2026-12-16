#pragma once

#include "Editor_Window.h"

NS_BEGIN(EffectEditor)

// 이펙트 미리보기 화면을 띄우고, 선택한 오브젝트나 이미터를 기즈모로 움직이는 창
class Scene_View final : public Editor_Window
{
public:
    Scene_View();
    ~Scene_View() override = default;

public:
    void Update(float timeDelta) override;
    void Render() override;

private:
    ImVec2 _viewportSize{};
    ImVec2 _viewportMin{};
    ImVec2 _viewportMax{};

    ImGuizmo::OPERATION _gizmoOperation{ ImGuizmo::TRANSLATE };
    ImGuizmo::MODE _gizmoMode{ ImGuizmo::LOCAL };

    int _pendingPreviewViewportWidth{ 0 };
    int _pendingPreviewViewportHeight{ 0 };
    bool _isViewportHovered{ false };
    bool _isViewportToolbarPinned{ false };
    bool _isViewportToolbarInteracting{ false };

private:
    void Handle_GizmoShortcut();
    void Render_CameraAxisOverlay();
    void Render_ViewportToolbarOverlay();
    void Render_GizmoOverlay();
    void Render_PreviewViewportOverlay();

private:
    void Sync_PreviewViewportInput();
    void Render_ViewportCanvas();
    void Handle_FocusRequest();
    bool Render_SelectedEmitterPreviewGizmo();
    void Render_SelectedObjectGizmo();

public:
    static Shared<Scene_View> Create();
};

NS_END
