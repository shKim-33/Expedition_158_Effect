#pragma once

// 엔진의 디버그용 new 매크로(DBG_NEW)가 ImGui 헤더 안의 new와 충돌하지 않도록 include하는 동안만 잠시 끈다
#ifdef new
#pragma push_macro("new")
#undef new
#define EFFECTEDITOR_RESTORE_NEW_MACRO
#endif

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include <imgui_internal.h>
#include <implot.h>

#include <ImGuizmo.h>
#include <imgui-node-editor/imgui_node_editor.h>

#ifdef EFFECTEDITOR_RESTORE_NEW_MACRO
#pragma pop_macro("new")
#undef EFFECTEDITOR_RESTORE_NEW_MACRO
#endif
