#pragma once

#include "Base.h"

NS_BEGIN(Engine)
class RenderTarget;
class ShaderCom;
class VIBuffer_Rect;
NS_END

NS_BEGIN(EffectEditor)

// 에디터의 작은 미리보기 창이 쓰는 후처리. HDR 타깃에 그린 장면을 에디터 후처리 설정대로 bloom, 톤 매핑을 거쳐 표시용 타깃으로 옮긴다
// 사용 순서: Ready() -> Begin_HDRTarget() -> 장면 그리기 -> Resolve() -> Get_SRV()
class EffectPreviewPostProcessRenderer final : public Base
{
public:
    EffectPreviewPostProcessRenderer(
        const wchar_t* displayTargetTag,
        const wchar_t* hdrTargetTag,
        const wchar_t* bloomTargetPrefix,
        uint32 width = 512,
        uint32 height = 512);
    ~EffectPreviewPostProcessRenderer() override;

public:
    void Resize(uint32 width, uint32 height);
    bool Ready(string& outStatusMessage);
    HRESULT Begin_HDRTarget() const;
    HRESULT Resolve() const;
    ShaderResourceView* Get_SRV() const;

private:
    bool Ready_DisplayTarget(string& outStatusMessage);
    bool Ready_HDRTarget(string& outStatusMessage);
    bool Ready_BloomTargets(string& outStatusMessage);
    bool Ready_PostProcessShader(string& outStatusMessage);
    bool Ready_PostProcessRect(string& outStatusMessage);
    HRESULT Render_PostProcessResolve() const;
    HRESULT Render_PostProcessToneMapping(const Shared<RenderTarget>& bloomTexture) const;
    HRESULT Render_PostProcessCopy() const;
    HRESULT Render_BloomPass(const Shared<RenderTarget>& dstTarget, const Shared<RenderTarget>& srcTarget, PostProcessPass pass) const;
    HRESULT Render_BloomUpsamplePass(
        const Shared<RenderTarget>& dstTarget,
        const Shared<RenderTarget>& smallTarget,
        const Shared<RenderTarget>& baseTarget) const;
    HRESULT Bind_PostProcessCommon(uint32 width, uint32 height) const;
    void Cleanup();

private:
    static constexpr auto kPostProcessShaderPath{ L"../../../Client/Bin/ShaderFiles/Shader_PostProcess.hlsl" };

    wstring _displayTargetTag{};
    wstring _hdrTargetTag{};
    wstring _bloomTargetPrefix{};
    uint32 _width{ 512 };
    uint32 _height{ 512 };
    Shared<RenderTarget> _displayTarget{};
    Shared<RenderTarget> _hdrTarget{};
    Shared<RenderTarget> _bloomHalfA{};
    Shared<RenderTarget> _bloomHalfB{};
    Shared<RenderTarget> _bloomQuarterA{};
    Shared<RenderTarget> _bloomQuarterB{};
    Shared<RenderTarget> _bloomEighthA{};
    Shared<RenderTarget> _bloomEighthB{};
    Shared<ShaderCom> _postProcessShader{};
    Shared<VIBuffer_Rect> _postProcessRect{};
};

NS_END
