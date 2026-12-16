#pragma once
#include "ScreenFx_Instance.h"
#include "ScreenFxCueTypes.h"

NS_BEGIN(Client)

// 화면의 채도를 낮춰 흑백에 가깝게 만드는 화면 효과
class WorldDesaturate_ScreenFx final : public ScreenFx_Instance
{
    GENERATED_SCREEN_FX(WorldDesaturate_ScreenFx)

public:
    struct DesaturateDesc : public ScreenFxDesc
    {
        DesaturateDesc()
        {
            duration = 0.35f;
        }

        float amount{ 1.f };
        float fadeInTime{ 0.05f };  // 시작한 뒤 이 시간(초) 동안 세기가 0에서 최대로 올라간다
        float fadeOutTime{ 0.15f }; // 끝나기 전 이 시간(초) 동안 세기가 0으로 내려간다
        ScreenFxShapeMode shapeMode{ ScreenFxShapeMode::FullScreen };
        Vec2 center{ 0.5f, 0.5f }; // 원의 중심. 화면 UV(0~1)
        float startRadius{ 0.f };
        float endRadius{ 1.f };
        float softness{ 0.05f };   // 원 가장자리가 흐려지는 폭
        bool invertShape{ false }; // true면 원 바깥에 효과를 건다
        ScreenFxExclusionMode exclusionMode{ ScreenFxExclusionMode::None };
    };

public:
    WorldDesaturate_ScreenFx() = default;
    ~WorldDesaturate_ScreenFx() override = default;

public:
    HRESULT Initialize(ScreenFxDesc* desc) override;
    HRESULT Bind_FxConstantBuffer(ShaderCom* shader) override;
    void Evaluate_At(float elapsedTime) override;

private:
    DesaturateDesc _originalDesc{};
    float _currentAmount{ 0.f };
    float _currentRadius{ 1.f };

private:
    float Compute_Envelope(float elapsedTime) const;

public:
    static Shared<WorldDesaturate_ScreenFx> Create(DesaturateDesc* desc);
};

NS_END
