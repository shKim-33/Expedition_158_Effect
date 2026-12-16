#pragma once

namespace EffectEditor
{
// EffectEditorApp이 에디터를 초기화할 때 넘기는 창 정보
struct EffectEditorDesc
{
    HWND hWnd{};
    WinMode winMode{ WinMode::Win };
    uint32 viewportWidth{};
    uint32 viewportHeight{};
};

// Editor_Context가 가진 게임 오브젝트 선택
struct EditorSelection
{
    Shared<GameObject> selectedObject{};
};

// 오브젝트에 시점을 맞춰 달라는 요청. Editor_Context가 보관하고 Scene 창이 한 번 꺼내 쓴다
struct EditorFocusRequest
{
    Shared<GameObject> targetObject{};
};

// 알림 창에 떠 있는 알림 하나
struct NotificationEntry
{
    string message{};
    NotifyType type{ NotifyType::Info };

    float duration{ 3.f }; // 표시 시간(초). 마지막 0.5초 동안 흐려지며 사라진다
    float timer{ 0.f };    // 표시한 뒤 지난 시간(초)
    float alpha{ 1.f };    // 0~1
};
}
