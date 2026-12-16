#pragma once

namespace EffectEditor
{
#define EDITOR GET_SINGLE(EffectEditorInstance)

// 알림 창에 메시지를 띄운다. 인자는 std::format 형식 문자열과 값들이다
#define NOTIFY(...) EffectEditorInstance::GetInstance()->Get_Notification()->Add_Notification(__VA_ARGS__)
#define NOTIFY_WARN(...) EffectEditorInstance::GetInstance()->Get_Notification()->Add_Notification_With_Type(NotifyType::Warning, __VA_ARGS__)

// u8 문자열 리터럴을 ImGui가 받는 const char*로 바꾼다. C++20에서 u8 리터럴은 char8_t 배열이다
#define U8(str) (const char*)u8##str
}
