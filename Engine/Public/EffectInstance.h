#pragma once
#include "EffectEmitter.h"
#include "EffectRuntime_Types.h"

NS_BEGIN(Engine)

// 이펙트 하나의 루트 오브젝트. EffectDefinition대로 이미터를 자식으로 만들고 재생, 정지, 완료 판정을 맡는다
// 직접 그리지는 않는다. 이 오브젝트를 옮기면 이미터가 따라온다
class ENGINE_DLL EffectInstance final : public GameObject
{
    GENERATED_GAMEOBJECT(EffectInstance, ObjectType::Effect)

public:
    EffectInstance(const ComPtr<Device>& device, const ComPtr<Context>& context);
    EffectInstance(const EffectInstance& prototype);
    ~EffectInstance() override;

public:
    HRESULT Initialize(void* arg) override;
    void BeginPlay() override;
    void Priority_Update(float timeDelta) override;
    void Update(float timeDelta) override;
    void Late_Update(float timeDelta) override;

public:
    HRESULT Play();
    void Stop();
    HRESULT Reset();
    HRESULT Reload_Definition(const Shared<const EffectDefinition>& definition);
    bool Is_Playing() const;
    bool Is_Finished() const;

public:
    void Set_Loop(bool loop) { _loop = loop; }
    bool Is_Loop() const { return _loop; }
    void Set_PlaybackPaused(bool paused) { _isPlaybackPaused = paused; }
    bool Is_PlaybackPaused() const { return _isPlaybackPaused; }
    void Set_PlaybackSpeed(float speed);
    void Set_MaterialRevealOverride(float alphaMultiplier, float alphaErosion);
    void Set_MaterialTintOverride(const vector<uint32>& emitterIds, const Vec4& targetTint, float strength);

public:
    void Bind_TrailSampleProvider(
        const Weak<IEffectTrailSampleProvider>& provider,
        const EffectHistorySourceGroupKey& sourceGroupKey = {});
    void Bind_SourcePointSampleProvider(
        const Weak<IEffectSourcePointSampleProvider>& provider,
        const EffectHistorySourceGroupKey& sourceGroupKey = {});
    void Bind_RibbonSourcePointSampleProvider(const Weak<IEffectSourcePointSampleProvider>& provider);

public:
    Shared<EffectEmitter> Find_EmitterById(uint32 emitterId) const;

private:
    enum class EffectPlaybackState : uint8
    {
        Stopped,  // 재생 전이거나 Stop으로 멈춘 상태
        Playing,
        Finished, // 모든 이미터가 끝난 상태
    };

private:
    EffectInstanceDesc _desc{};

private:
    EffectPlaybackState _playbackState{ EffectPlaybackState::Stopped };
    bool _loop{ false };
    bool _isPlaybackPaused{ false };
    float _playbackSpeed{ 1.f };
    uint32 _effectPlaybackSeed{ 0 };

private:
    vector<Shared<EffectEmitter>> _emitters{};

private:
    uint64 _sharedHistoryFrameSerial{};
    Shared<IEffectTrailSampleProvider> _sharedTrailSampleProvider{};
    Shared<IEffectSourcePointSampleProvider> _sharedSourcePointSampleProvider{};

private:
    HRESULT Ready_Emitters();
    bool Try_ReloadEmitters(const EffectDefinition& definition);
    void Sync_Emitters();
    void Evaluate_Finished();
    void Restart_LoopIfNeeded();
    void Clear_Emitters();
    bool Is_SharedSourceHistoryEnabled() const;
    void Clear_SharedHistoryCache();

public:
    static Shared<EffectInstance> Create(const ComPtr<Device>& device, const ComPtr<Context>& context);
    Shared<GameObject> Clone(void* arg) override;
    void Free() override;
};

NS_END
