#pragma once

// 텍스처 표(DT_Texture.json)에서 텍스처의 id, 경로, 포맷을 찾아 에디터 화면에 보여 줄 글자로 만든다
// 표 파일이 바뀌면 다음에 찾을 때 다시 읽는다
namespace EffectEditor::TextureDisplayInfoResolver
{
    struct TextureDisplayInfo
    {
        string id{};
        string path{};
        string fileName{};
        string format{};
    };

    const TextureDisplayInfo* FindTextureInfoById(const string& textureId);
    bool TryFindTextureIdByFilePath(const fs::path& filePath, string& outTextureId);

    string FormatTextureId(const string& textureId);
    string MakeTextureTooltip(const string& textureId);
}
