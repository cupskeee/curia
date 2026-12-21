// SPDX-License-Identifier: MIT
#pragma once

#include <imgui.h>

#include <string>

// The two kinds of button of the window. ImGui's own colours are set by ui/theme.h.
namespace curia::ui {

// A button in the accent colour. A disabled one has its own colours instead of a faded look, so
// its text stays readable.
bool accentButton(const std::string& caption, bool enabled, ImVec2 size);

// A quieter button (Copy, a suggested question): the answer's own background, ink text, a thin
// border. `width` 0 = as wide as its text needs.
bool quietButton(const std::string& caption, bool enabled = true, float width = 0.0F);

}  // namespace curia::ui
