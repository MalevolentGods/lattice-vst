#pragma once
#include "vstgui/lib/ccolor.h"
namespace lattice::ui {
using VSTGUI::CColor;
inline constexpr CColor ink{12, 19, 34}, panel{23, 34, 54}, rim{47, 64, 87}, paper{233, 241, 249},
    soft{158, 177, 200}, gold{247, 202, 119}, mint{111, 223, 198};
inline constexpr CColor colors[] = {{255, 162, 143}, mint, {191, 156, 248}};
} // namespace lattice::ui
