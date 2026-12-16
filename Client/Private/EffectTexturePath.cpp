#include "EffectTexturePath.h"

#include "GameInstance.h"

namespace Client::EffectTexturePath
{
wstring Resolve_ByGuid(const string& textureGuid)
{
    if (GAME == nullptr || textureGuid.empty())
        return {};

    const AssetMeta* assetMeta = GAME->Find_AssetByGUID(textureGuid);
    if (assetMeta == nullptr || assetMeta->type != "Texture")
        return {};

    const wstring resolvedPath = GAME->Resolve_AssetPath(textureGuid);
    return !resolvedPath.empty() && fs::exists(resolvedPath) ? resolvedPath : wstring{};
}

wstring Resolve_ByPath(const string& texturePath)
{
    if (texturePath.empty())
        return {};

    fs::path candidatePath = String::ToWString(texturePath);
    if (candidatePath.is_relative() && GAME != nullptr)
        candidatePath = fs::path(GAME->Get_AssetRoot()) / candidatePath;

    candidatePath = candidatePath.lexically_normal();
    return fs::exists(candidatePath) ? candidatePath.wstring() : wstring{};
}

wstring Resolve(const string& textureGuid, const string& texturePath)
{
    wstring resolvedPath = Resolve_ByGuid(textureGuid);
    if (resolvedPath.empty())
        resolvedPath = Resolve_ByPath(texturePath);

    return resolvedPath;
}

wstring Resolve_WithWarning(const char* ownerName, const char* slotName, const string& textureGuid, const string& texturePath)
{
    const wstring guidResolvedPath = Resolve_ByGuid(textureGuid);
    const wstring pathResolvedPath = Resolve_ByPath(texturePath);

    if (!guidResolvedPath.empty())
    {
        if (!pathResolvedPath.empty() && !Is_SamePath(guidResolvedPath, pathResolvedPath))
        {
            LOG_WARN(
                "{} {} texture GUID/path mismatch. guid='{}', path='{}', guidResolvedPath='{}'.",
                ownerName,
                slotName,
                textureGuid,
                texturePath,
                String::ToString(guidResolvedPath)
            );
        }
        return guidResolvedPath;
    }

    if (pathResolvedPath.empty())
        LOG_WARN("{} {} texture resolve failed. guid='{}', path='{}'.", ownerName, slotName, textureGuid, texturePath);
    else
        LOG_WARN("{} {} texture fell back to path. guid='{}', path='{}'.", ownerName, slotName, textureGuid, texturePath);

    return pathResolvedPath;
}

bool Is_SamePath(const wstring& lhs, const wstring& rhs)
{
    if (lhs.empty() || rhs.empty())
        return false;

    return fs::path(lhs).lexically_normal() == fs::path(rhs).lexically_normal();
}
}
