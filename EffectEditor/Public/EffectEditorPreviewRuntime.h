#pragma once

#include "EffectAuthoring_Types.h"
#include "EffectInstancePool.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(EffectEditor)

class TrailPreviewController;

// 에디터에서 작성 중인 이미터를 이펙트 정의로 바꿔 EffectInstancePool에서 빌린 인스턴스로 재생한다
// Trail 게이트가 Window 모드면 Trail 이미터만 따로 떼어, 게이트가 열릴 때마다 새 Trail 줄기를 하나씩 재생한다
class EffectEditorPreviewRuntime final
{
public:
    HRESULT Initialize(const wstring& layerTag);
    void Bind_TrailPreviewSources(
        const Weak<IEffectTrailSampleProvider>& trailSampleProvider,
        const Weak<IEffectSourcePointSampleProvider>& sourcePointSampleProvider,
        const Weak<TrailPreviewController>& trailPreviewController);
    void Update(float timeDelta);

    HRESULT Restart_FromAuthoring(const vector<AuthoringEmitter>& emitters, const HistoryBudgetData& historyBudget);
    HRESULT Reset_Runtime();
    bool Is_Finished() const;
    void Apply_PreviewEmitterTransformOverrides(const vector<AuthoringEmitter>& emitters);
    bool Try_GetPreviewEmitterWorldMatrix(uint32 emitterId, Matrix& outWorldMatrix) const;

    void Clear();

private:
    // 게이트가 한 번 열려 있는 동안 재생하는 Trail 줄기 하나
    struct PreviewTrailStrokeRuntime
    {
        EffectInstancePool::EffectHandle poolHandle{};
        Shared<bool> sampleEnabled{};                        // false로 바꾸면 sampleProvider가 더 이상 위치를 주지 않는다
        Shared<IEffectTrailSampleProvider> sampleProvider{};
        bool isDraining{ false };                            // 게이트가 닫혀 남은 꼬리가 사라지기를 기다리는 중
        float drainElapsed{ 0.f };
        float drainDuration{ 0.25f };                        // Trail 이미터의 가장 긴 segmentLifetime(초). 지나면 풀에 돌려준다
    };

private:
    wstring _layerTag{};
    EffectInstancePool::EffectHandle _previewPoolHandle{};
    Shared<const EffectDefinition> _currentPreviewDefinition{};
    Shared<const EffectDefinition> _currentPreviewTrailDefinition{};
    vector<PreviewTrailStrokeRuntime> _previewTrailStrokes{};
    vector<AuthoringEmitter> _currentAuthoringEmitters{};
    bool _wasTrailPreviewGateOpen{ false };
    Weak<IEffectTrailSampleProvider> _trailPreviewSampleProvider{};
    Shared<IEffectSourcePointSampleProvider> _ribbonPreviewSampleProvider{};
    Shared<IEffectSourcePointSampleProvider> _sourceHistoryPreviewSampleProvider{};
    Shared<IEffectSourcePointSampleProvider> _sourceHistorySpriteTrailPreviewSampleProvider{};
    Weak<TrailPreviewController> _trailPreviewController{};

private:
    HRESULT Restart_FromDefinition(const Shared<const EffectDefinition>& previewDefinition);
    void Update_PreviewTrailStrokes(float timeDelta);
    HRESULT Start_PreviewTrailStroke();
    void Begin_PreviewTrailStrokeDrain(PreviewTrailStrokeRuntime& runtime);
    void Drain_ActivePreviewTrailStrokes();
    void Clear_PreviewTrailStrokes();
};

NS_END
