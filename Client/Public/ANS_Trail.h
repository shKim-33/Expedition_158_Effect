#pragma once

#include "AnimNotifyState.h"
#include "TrailAnchor_Asset.h"

NS_BEGIN(Client)

class EffectCom;

// 애니메이션의 한 구간 동안 무기 궤적(Trail) 이펙트를 재생하는 notify
// Trail은 밑동(base)과 끝(tip) 두 점을 이어 그린다. 두 점을 어디서 가져올지와, 구간 진행에 따라 두 점을 옮기는 커브를 여기서 정한다
class ANS_Trail : public AnimNotifyState
{
    GENERATED_ANIM_NOTIFY_STATE(ANS_Trail)

public:
    // 밑동과 끝 두 점을 어디서 가져올지
    enum class TrailAnchorSource : uint8
    {
        ModelDefault,  // 파츠 모델에 미리 저장해 둔 Trail 앵커
        NotifyBonePair // 이 notify에 적어 둔 본 두 개와 오프셋
    };

    // 커브에서 다음 키까지 값을 잇는 방식. 끝점 늘이기와 위치 오프셋 커브가 함께 쓴다
    enum class CurveInterpolation : uint8
    {
        Linear,
        Constant // 다음 키 전까지 이 키의 값을 유지한다
    };

    struct TipExtendKey
    {
        float phase = 0.f; // notify 구간 진행도(0~1)
        float value = 0.f; // 끝점을 밑동에서 끝 방향으로 더 밀어내는 거리
        CurveInterpolation interpolation = CurveInterpolation::Linear;
    };

    struct TipExtendCurve
    {
        bool enabled = false;
        vector<TipExtendKey> keys{};
    };

    struct LocalOffsetKey
    {
        float phase = 0.f;
        Vec3 value = Vec3::Zero; // 앵커의 로컬 위치에 더하는 오프셋
        CurveInterpolation interpolation = CurveInterpolation::Linear;
    };

    struct LocalOffsetCurve
    {
        bool enabled = false;
        vector<LocalOffsetKey> keys{};
    };

public:
    ANS_Trail() = default;
    ~ANS_Trail() override = default;

public:
    string Get_TypeName() const override { return "ANS_Trail"; }

    void On_Begin(const AnimNotifyContext& context) override;
    void On_Tick(const AnimNotifyContext& context) override;
    void On_End(const AnimNotifyContext& context) override;
    json To_Json() const override;
    void From_Json(const json& data) override;

public:
    static float Evaluate_TipExtendCurve(const TipExtendCurve& curve, float phase);
    static Vec3 Evaluate_LocalOffsetCurve(const LocalOffsetCurve& curve, float phase);
    static TrailAnchorAsset Make_OffsetTrailAnchorAsset(
        const TrailAnchorAsset& source,
        const TipExtendCurve& tipExtendCurve,
        const LocalOffsetCurve& baseLocalOffsetCurve,
        const LocalOffsetCurve& tipLocalOffsetCurve,
        float phase);

    const TipExtendCurve& Get_TipExtendCurve() const { return _tipExtendCurve; }
    const LocalOffsetCurve& Get_BaseLocalOffsetCurve() const { return _baseLocalOffsetCurve; }
    const LocalOffsetCurve& Get_TipLocalOffsetCurve() const { return _tipLocalOffsetCurve; }
    TrailAnchorSource Get_TrailAnchorSource() const { return _trailAnchorSource; }
    const string& Get_BaseBoneName() const { return _baseBoneName; }
    const Vec3& Get_BaseLocalOffset() const { return _baseLocalOffset; }
    const string& Get_TipBoneName() const { return _tipBoneName; }
    const Vec3& Get_TipLocalOffset() const { return _tipLocalOffset; }

    void Set_TipExtendCurve(const TipExtendCurve& curve);
    void Set_BaseLocalOffsetCurve(const LocalOffsetCurve& curve);
    void Set_TipLocalOffsetCurve(const LocalOffsetCurve& curve);
    void Set_TrailAnchorSource(TrailAnchorSource source)
    {
        _trailAnchorSource = source;
        if (_trailAnchorSource == TrailAnchorSource::ModelDefault)
            Clear_NotifyBonePair();
    }
    void Set_BaseBoneName(const string& boneName) { _baseBoneName = boneName; }
    void Set_BaseLocalOffset(const Vec3& localOffset) { _baseLocalOffset = localOffset; }
    void Set_TipBoneName(const string& boneName) { _tipBoneName = boneName; }
    void Set_TipLocalOffset(const Vec3& localOffset) { _tipLocalOffset = localOffset; }
    void Clear_NotifyBonePair();

private:
    wstring _effectName{};
    wstring _partTag = L"Part_Weapon";
    wstring _layerTag = L"Layer_Effect";
    TrailAnchorSource _trailAnchorSource = TrailAnchorSource::ModelDefault;
    string _baseBoneName{};
    Vec3 _baseLocalOffset{ Vec3::Zero };
    string _tipBoneName{};
    Vec3 _tipLocalOffset{ Vec3::Zero };
    TipExtendCurve _tipExtendCurve{};
    LocalOffsetCurve _baseLocalOffsetCurve{};
    LocalOffsetCurve _tipLocalOffsetCurve{};
    uint64 _trailNotifyToken = 0;
    string _trailNotifyAnimationName{};
    float _trailNotifyStartSec = 0.f;
    float _trailNotifyEndSec = 0.f;
    float _trailNotifyLastTimeSec = 0.f;

private:
    static const char* Get_TrailAnchorSourceName(TrailAnchorSource source);
    static const char* Get_CurveInterpolationName(CurveInterpolation interpolation);
    static TrailAnchorSource Parse_TrailAnchorSource(const json& data);
    static CurveInterpolation Parse_CurveInterpolation(const json& data);
    static bool Has_TipExtendCurvePayload(const TipExtendCurve& curve);
    static json TipExtendCurve_ToJson(const TipExtendCurve& curve);
    static TipExtendCurve TipExtendCurve_FromJson(const json& data);
    static json LocalOffsetCurve_ToJson(const LocalOffsetCurve& curve);
    static LocalOffsetCurve LocalOffsetCurve_FromJson(const json& data);
    static void Normalize_TipExtendCurve(TipExtendCurve& curve);
    static void Normalize_LocalOffsetCurve(LocalOffsetCurve& curve);

    static uint64 Generate_TrailNotifyToken();
    Shared<EffectCom> Resolve_EffectCom(const AnimNotifyContext& context) const;
};

NS_END
