#pragma once

#include "Base.h"

NS_BEGIN(EffectEditor)

// ImGui, ImPlot 컨텍스트와 Win32, DX11 백엔드를 만들고 프레임마다 ImGui 프레임을 열고 그린다
class ImGui_Manager final : public Base
{
public:
    ImGui_Manager() = default;
    ~ImGui_Manager() override;

public:
    HRESULT Initialize(HWND hWnd, const ComPtr<Device>& device, const ComPtr<Context>& context);
    void Update(float timeDelta);
    void Render();

private:
    void ShutDown();
    void ImGuiStyleSetting();
    static string Get_ClientResourcePath(const wchar_t* relativePath);

public:
    static Unique<ImGui_Manager> Create(HWND hWnd, const ComPtr<Device>& device, const ComPtr<Context>& context);
    void Free() override;
};

NS_END
