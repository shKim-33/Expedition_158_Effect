#pragma once
#include "VIBuffer.h"

NS_BEGIN(Engine)

// 정점 버퍼 하나를 인스턴스 버퍼의 원소 수만큼 되풀이해 그리는 버퍼의 공통 기반
// _instanceVB와 아래 세 값은 파생 클래스가 채운다
class ENGINE_DLL VIBufferCom_Instance abstract : public VIBuffer
{
public:
    VIBufferCom_Instance(const ComPtr<Device>& device, const ComPtr<Context>& context);
    VIBufferCom_Instance(const VIBufferCom_Instance& prototype);
    ~VIBufferCom_Instance() override = default;

public:
    HRESULT Bind_Resources() override;
    HRESULT Render() override;

protected:
    ComPtr<Buffer> _instanceVB{};

    uint32 _instanceStride{};
    uint32 _instanceCount{};
    uint32 _verticesPerInstance{};

public:
    Shared<Component> Clone(void* arg) override = 0;
};

NS_END
