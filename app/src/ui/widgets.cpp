// SPDX-License-Identifier: MIT
#include "ui/widgets.h"

#include "ui/theme.h"

namespace curia::ui {

bool accentButton(const std::string& caption, bool enabled, ImVec2 size) {
    namespace p = palette;
    if (enabled) {
        ImGui::PushStyleColor(ImGuiCol_Text, p::kOnAccent.vec4());
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, p::kDisabledText.vec4());
        ImGui::PushStyleColor(ImGuiCol_Button, p::kDisabled.vec4());
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, p::kDisabled.vec4());
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, p::kDisabled.vec4());
        ImGui::BeginDisabled();
    }
    const bool pressed = ImGui::Button(caption.c_str(), size);
    if (enabled) {
        ImGui::PopStyleColor(1);
    } else {
        ImGui::EndDisabled();
        ImGui::PopStyleColor(4);
    }
    return pressed && enabled;
}

bool quietButton(const std::string& caption, bool enabled, float width) {
    namespace p = palette;
    ImGui::PushStyleColor(ImGuiCol_Text, enabled ? p::kInk.vec4() : p::kDisabledText.vec4());
    ImGui::PushStyleColor(ImGuiCol_Button, p::kAnswer.vec4());
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, p::kQuestion.vec4());
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, p::kRule.vec4(0.6F));
    const bool pressed = ImGui::Button(caption.c_str(), ImVec2(width, 0.0F));
    ImGui::PopStyleColor(4);
    return pressed;
}

}  // namespace curia::ui
