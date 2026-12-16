#pragma once

NS_BEGIN(Client)

// 화면 효과가 걸리는 범위
enum class ScreenFxShapeMode : int32
{
    FullScreen,
    Circle // center를 중심으로 한 원. 반지름은 재생 동안 startRadius에서 endRadius로 변한다
};

enum class ScreenFxCueType : int32
{
    Flash,
    WorldDesaturate
};

// 화면 효과에서 빼 줄 대상
enum class ScreenFxExclusionMode : int32
{
    None,
    MarkedObjects // 제외 표시가 된 오브젝트에는 효과를 걸지 않는다
};

NS_END
