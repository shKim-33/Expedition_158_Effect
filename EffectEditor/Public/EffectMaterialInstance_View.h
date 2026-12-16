#pragma once
#include "Editor_Window.h"

#include "DetailPropertyContext.h"
#include "EffectAuthoring_Types.h"
#include "Emitter_View.h"

NS_BEGIN(Engine)
class Texture;
NS_END

NS_BEGIN(EffectEditor)

class EffectMaterial_View;
class EffectMaterialPreviewRenderer;

// Draw_InstanceProperties()에서 Two Sided 항목을 어떻게 보여 줄지. 이미터 종류마다 렌더러 지원이 다르다
enum class EffectMaterialTwoSidedDisplayMode : uint8
{
    EditableImplemented,
    EditableUnimplemented, // 값은 저장하지만 렌더러가 아직 적용하지 않는다. Trail, Ribbon
    ForcedEnabledReadOnly, // 렌더러가 항상 양면으로 그린다. Sprite
};

// Draw_InstanceProperties()에서 distortion shape 항목을 어떻게 보여 줄지
enum class EffectMaterialDistortionShapeControlMode : uint8
{
    Editable,      // AirSheath를 뺀 shape를 쓴다
    TrailEditable, // None과 Trail 전용 AirSheath만 쓴다
    MeshUnsupported,
    BeamUnsupported,
};

// blend mode와 alpha cutoff를 머티리얼 자체가 아닌 다른 곳에서 가져올 때 넘긴다
// 넘기면 두 값은 읽기 전용으로 보여 준다. MeshData 창이 쓴다
struct EffectMaterialRenderPolicyBinding
{
    EffectMaterialBlendMode blendMode{ EffectMaterialBlendMode::AlphaBlend };
    float alphaCutoff{ 0.5f };
    const char* sourceLabel{ "Required" }; // 값이 어디서 왔는지 보여 줄 이름
};

// 이미터 Required 모듈의 머티리얼 값을 편집하는 창
// 속성 그리기는 static Draw_InstanceProperties()로 떼어 MeshData 창도 함께 쓴다
class EffectMaterialInstance_View final : public Editor_Window
{
public:
    EffectMaterialInstance_View();
    ~EffectMaterialInstance_View() override;

public:
    void Update(float timeDelta) override;
    void Pre_Render() override;
    void Render() override;
    static bool Draw_InstanceProperties(
        DetailPropertyContext& detailPropertyContext,
        map<string, Shared<Texture>>& textureThumbnailCache,
        EffectMaterialInstanceData& material,
        bool* outRestartPreview,
        EffectMaterialTwoSidedDisplayMode twoSidedDisplayMode = EffectMaterialTwoSidedDisplayMode::EditableImplemented,
        EffectMaterialDistortionShapeControlMode distortionShapeControlMode = EffectMaterialDistortionShapeControlMode::Editable,
        const EffectMaterialRenderPolicyBinding* renderPolicyBinding = nullptr,
        const char* mainTextureSourceLockTooltip = nullptr);

public:
    void Open_Instance(uint32 emitterId, uint32 moduleId);

private:
    uint32 _targetEmitterId{ 0 };
    uint32 _targetModuleId{ 0 };
    DetailPropertyContext _detailPropertyContext{};
    Unique<EffectMaterialPreviewRenderer> _previewRenderer{};
    map<string, Shared<Texture>> _textureThumbnailCache{};

    bool _hasPendingAuthoringEdit{ false };
    EffectAuthoringSelection _pendingAuthoringSelection{};
    Emitter_View::AuthoringSnapshot _pendingAuthoringSnapshot{};
    string _pendingAuthoringDescription{};

private:
    bool Resolve_Target(Shared<Emitter_View>& outEmitterView, AuthoringEmitter*& outEmitter, RequiredModuleData*& outRequiredData) const;
    void Apply_MaterialChanged(const Shared<Emitter_View>& emitterView, AuthoringEmitter& emitter, const RequiredModuleData& requiredData);
    void Begin_PendingAuthoringEdit(
        const Shared<Emitter_View>& emitterView,
        const EffectAuthoringSelection& selection,
        const Emitter_View::AuthoringSnapshot& beforeSnapshot,
        const string& description);
    void Commit_PendingAuthoringEditIfIdle(const Shared<Emitter_View>& emitterView);
    void Commit_PendingAuthoringEdit(const Shared<Emitter_View>& emitterView);

public:
    static Shared<EffectMaterialInstance_View> Create();
};

NS_END
