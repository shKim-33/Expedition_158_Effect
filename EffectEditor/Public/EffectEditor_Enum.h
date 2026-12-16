#pragma once

namespace EffectEditor
{
// 미리보기 재생 상태. 게임 시간이 흐르는지와 어느 카메라를 쓰는지가 이 값으로 정해진다
enum class EffectEditorRuntimeState : uint8
{
    Edit,  // 시간이 멈춘 편집 상태. Stop()으로 돌아오면 미리보기를 처음 상태로 되돌린다
    Play,
    Pause, // 시간이 멈추지만 한 프레임씩 진행할 수 있다
};

// 에디터가 포커스를 옮길 뷰포트 창. 재생하면 Game, 멈추거나 편집으로 돌아오면 Scene으로 옮긴다
enum class EditorViewportTarget : uint8
{
    Scene,
    Game,
};

// 미리보기 화면 해상도를 정하는 방식
enum class PreviewViewportMode : uint8
{
    Auto,   // Scene 창 크기를 따른다
    Manual, // 사용자가 지정한 크기를 유지한다
};

// Trail 미리보기를 언제 켤지 정한다
enum class TrailPreviewGateMode : uint8
{
    Always,
    Window, // 반복 주기 안에서 시작 비율과 끝 비율 사이에 있을 때만 켠다
};

enum class NotifyType : uint8
{
    Info,
    Success,
    Warning,
    Error,
};
}
