#pragma once
#include "Base.h"

NS_BEGIN(Engine)

// compute shader가 읽고 쓰는 구조체 배열 버퍼. 읽기용 SRV와 쓰기용 UAV를 함께 만든다
class ENGINE_DLL ComputeStructuredBuffer final : public Base
{
public:
    ComputeStructuredBuffer(const ComPtr<Device>& device, const ComPtr<Context>& context);
    ~ComputeStructuredBuffer() override;

public:
    HRESULT Initialize(uint32 elementSize, uint32 elementCount, const void* initialData = nullptr);

    HRESULT Update_Data(const void* data, uint32 elementCount);
    HRESULT Read_Data(void* outData, uint32 elementCount);

    Buffer* Get_Buffer() const { return _buffer.Get(); }
    ShaderResourceView* Get_SRV() const { return _srv.Get(); }
    UnorderedAccessView* Get_UAV() const { return _uav.Get(); }

    uint32 Get_ElementCount() const { return _elementCount; }

private:
    ComPtr<Device> _device{};
    ComPtr<Context> _context{};

    ComPtr<Buffer> _buffer{};
    ComPtr<ShaderResourceView> _srv{};
    ComPtr<UnorderedAccessView> _uav{};
    ComPtr<Buffer> _readbackBuffer{};

    uint32 _elementSize{ 0 };
    uint32 _elementCount{ 0 };

    HRESULT Ready_Views();

public:
    static Shared<ComputeStructuredBuffer> Create(
        const ComPtr<Device>& device,
        const ComPtr<Context>& context,
        uint32 elementSize,
        uint32 elementCount,
        const void* initialData = nullptr);
    void Free() override;
};

NS_END
