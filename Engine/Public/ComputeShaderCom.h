#pragma once
#include "Component.h"

NS_BEGIN(Engine)

// compute shader 하나를 컴파일해 들고, 슬롯 바인딩과 Dispatch를 맡는다
// Bind_*로 묶은 슬롯은 Dispatch가 끝나면 전부 풀리므로 Dispatch할 때마다 다시 묶어야 한다
// UAV가 묶인 채 남으면 같은 버퍼를 그리기 쪽에서 읽을 수 없기 때문이다
class ENGINE_DLL ComputeShaderCom final : public Component
{
public:
    ComputeShaderCom(const ComPtr<Device>& device, const ComPtr<Context>& context);
    ComputeShaderCom(const ComputeShaderCom& prototype);
    ~ComputeShaderCom() override;

public:
    HRESULT Initialize_Prototype(const wchar_t* shaderFilePath, const char* entryPoint);

    HRESULT Bind_SRV(uint32 slot, ShaderResourceView* srv);
    HRESULT Bind_UAV(uint32 slot, UnorderedAccessView* uav);
    HRESULT Bind_ConstantBuffer(uint32 slot, Buffer* buffer);
    HRESULT Dispatch(uint32 groupX, uint32 groupY, uint32 groupZ);

private:
    static constexpr uint32 kSrvSlotCount{ D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT };
    static constexpr uint32 kUavSlotCount{ D3D11_PS_CS_UAV_REGISTER_COUNT };
    static constexpr uint32 kConstantBufferSlotCount{ D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT };

    ComPtr<ComputeShader> _computeShader{};

    vector<uint32> _boundSRVSlots{};
    vector<uint32> _boundUAVSlots{};
    vector<uint32> _boundConstantBufferSlots{};

    void Clear_Bindings();
    static void Track_Slot(vector<uint32>& slots, uint32 slot);

public:
    static Shared<ComputeShaderCom> Create(
        const ComPtr<Device>& device,
        const ComPtr<Context>& context,
        const wchar_t* shaderFilePath,
        const char* entryPoint);
    Shared<Component> Clone(void* arg) override;
    void Free() override;
};

NS_END
