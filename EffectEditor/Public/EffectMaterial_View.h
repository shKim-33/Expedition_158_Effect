#pragma once

#include "Editor_Window.h"
#include "EffectMaterialAuthoring_Types.h"

NS_BEGIN(EffectEditor)

class EffectMaterialPreviewRenderer;

// EffectMaterial 에셋 하나를 골라 값과 미리보기를 보여 주는 읽기 전용 창
// Detail 창의 머티리얼 슬롯도 Open_Preset()으로 에셋을 불러온 뒤 선택된 값을 복사해 간다
class EffectMaterial_View final : public Editor_Window
{
public:
    EffectMaterial_View();
    ~EffectMaterial_View() override;

public:
    void Update(float timeDelta) override;
    void Pre_Render() override;
    void Render() override;

public:
    void Open_PresetBrowser();
    void Open_Preset(const wstring& filePath);

    bool Has_SelectedPreset() const;
    const EffectMaterialInstanceData& Get_SelectedPresetMaterial() const;

private:
    vector<string> _presetGuids{};
    wstring _selectedPresetPath{};
    string _selectedPresetGuid{};
    string _selectedPresetType{};
    EffectMaterialInstanceData _selectedPresetMaterial{};
    string _statusMessage{};
    Unique<EffectMaterialPreviewRenderer> _previewRenderer{};

private:
    void Render_PresetInfo();
    void Render_PresetPreview(bool fillAvailableHeight);
    void Render_MaterialInstanceTable(const char* tableId, const EffectMaterialInstanceData& material) const;
    void Refresh_PresetList();
    bool Load_PresetGuid(const string& guid);
    bool Load_PresetFile(const wstring& filePath);

public:
    static Shared<EffectMaterial_View> Create();
};

NS_END
