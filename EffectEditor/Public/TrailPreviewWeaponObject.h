#pragma once

#include "PartObject.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)
class ModelCom;
class ShaderCom;
NS_END

NS_BEGIN(Client)
class PlayableParts;
NS_END

NS_BEGIN(EffectEditor)

class TrailPreviewPlayerObject;

// Trail 미리보기 플레이어가 드는 무기. 손 소켓(kWeaponSocketName)에 붙여 그리고, 무기 기준 좌표로 Trail 기준점과 소스 위치를 뽑아 준다
// 기준점은 에디터의 *LocalOffset 값을 무기 로컬 좌표로 그대로 쓴다. 소켓을 못 찾으면 플레이어 기준 kFallbackLocalPosition에 둔다
class TrailPreviewWeaponObject final : public PartObject, public IEffectTrailSampleProvider, public IEffectSourcePointSampleProvider
{
public:
    TrailPreviewWeaponObject(const ComPtr<Device>& device, const ComPtr<Context>& context);
    TrailPreviewWeaponObject(const TrailPreviewWeaponObject& prototype);
    ~TrailPreviewWeaponObject() override = default;

public:
    HRESULT Initialize_Prototype() override { return S_OK; }
    HRESULT Initialize(void* arg) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;
    HRESULT Render() override;

public:
    bool Has_TrailSample() const;
    Vec3 Get_TrailBaseWorldPosition() const { return _trailBaseWorldPosition; }
    Vec3 Get_TrailTipWorldPosition() const { return _trailTipWorldPosition; }
    Vec3 Get_SourcePointWorldPosition() const { return _sourcePointWorldPosition; }

    bool Try_GetTrailSample(EffectTrailSample& outSample) const override;
    bool Try_GetSourcePointSample(EffectSourcePointSample& outSample) const override;

private:
    static constexpr auto kWeaponModelRelativePath{
        L"../../../Client/Bin/Resources/Effects/Models/Editor_TrailPreview/Lanceram_TrailPreview.model" };
    static constexpr auto kWeaponSocketName{ "Weapon_R" };

    inline static const Vec3 kWeaponAttachRotationDegrees{ -90.f, -60.f, 210.f };
    inline static const Vec3 kFallbackLocalPosition{ 0.65f, 0.9f, 0.15f };
    inline static const float kTrailAnchorMarkerRadius{ 0.03f };

private:
    Shared<ModelCom> _weaponModel{};
    Shared<ShaderCom> _weaponShader{};

private:
    Matrix _weaponWorldMatrix{ Matrix::Identity };
    Vec3 _trailBaseWorldPosition{};
    Vec3 _trailTipWorldPosition{};
    Vec3 _sourcePointWorldPosition{};
    Quat _weaponWorldRotation{ Quat::Identity };
    bool _hasTrailSample{ false };
    bool _socketWarningLogged{ false };
    bool _socketDebugLogged{ false };

private:
    wstring Resolve_ClientResourcePath(const wchar_t* relativePath) const;
    HRESULT Ready_Components();
    HRESULT Ready_WeaponModel();
    void Configure_WeaponMaterials();

private:
    Shared<TrailPreviewPlayerObject> Get_PlayerOwner() const;
    PlayableParts* Get_BodyPart() const;
    Matrix Get_PlayerWorldMatrix() const;

private:
    Matrix Build_WeaponOffsetMatrix() const;
    void Update_WeaponWorldMatrix();
    void Update_FallbackWorldMatrix(const Matrix& playerWorldMatrix);
    void Update_TrailPoints();

private:
    void Draw_TrailAnchorMarkers() const;
    void Draw_TrailAnchorMarker(const Vec3& worldPosition, const Color& color) const;
    void Log_AttachmentSocket(const PlayableParts& bodyPart, const Matrix& playerWorldMatrix);
    HRESULT Bind_ShaderResources(uint32 meshIndex);

public:
    static Shared<TrailPreviewWeaponObject> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
