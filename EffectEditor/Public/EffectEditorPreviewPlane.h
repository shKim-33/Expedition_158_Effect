#pragma once
#include "GameObject.h"

NS_BEGIN(Engine)
class ModelCom;
class ShaderCom;
class Texture;
NS_END

NS_BEGIN(EffectEditor)

// 에디터 씬 바닥에 까는 평면. Is_PreviewPlaneVisible()이 켜져 있을 때만 그린다
class EffectEditorPreviewPlane final : public GameObject
{
public:
    EffectEditorPreviewPlane(const ComPtr<Device>& device, const ComPtr<Context>& context);
    EffectEditorPreviewPlane(const EffectEditorPreviewPlane& prototype);
    ~EffectEditorPreviewPlane() override = default;

public:
    HRESULT Initialize_Prototype() override { return S_OK; }
    HRESULT Initialize(void* arg) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

private:
    // Shader_EffectMesh에 인스턴스 정점 하나로 넘기는 값. 필드 순서와 크기가 셰이더 입력 배치와 같아야 한다
    struct PreviewPlaneInstance
    {
        Matrix world{};
        Vec4 color{ 1.f, 1.f, 1.f, 1.f };
        Vec2 lifeTime{};
        Vec2 padding{};
    };

private:
    static constexpr auto kModelPath{ L"Effects/Models/Plane.model" };
    static constexpr auto kTexturePath{ L"Effects/Textures/Shared/DefaultDiffuse.dds" };
    static constexpr auto kShaderId{ L"Shader_EffectMesh" };
    static constexpr uint32 kMaskedTwoSidedPassIndex{ 5u };
    static constexpr int kOpacitySourceAlpha{ 0 };
    static constexpr float kModelPreTransformScale{ 0.01f };

    inline static const Vec3 kWorldScale{ 60.f, 60.f, 60.f };
    inline static const Vec3 kWorldPosition{ 0.f, -0.01f, 0.f };
    inline static const Vec3 kWorldRotationDegrees{ 90.f, 0.f, 0.f };
    inline static const Vec2 kMainUVScale{ 10.f, 10.f };

private:
    Shared<ModelCom> _model{};
    Shared<ShaderCom> _shader{};
    Shared<Texture> _texture{};
    ComPtr<Buffer> _instanceBuffer{};

private:
    HRESULT Ready_Components();
    HRESULT Ready_Model();
    HRESULT Ready_Texture();
    HRESULT Ready_InstanceBuffer();
    wstring Resolve_ResourcePath(const wchar_t* relativePath) const;

private:
    HRESULT Bind_ShaderResources();

public:
    static Shared<EffectEditorPreviewPlane> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
