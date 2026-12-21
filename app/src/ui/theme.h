// SPDX-License-Identifier: MIT
#pragma once

#include <imgui.h>

#include <cstdint>

// The look of the chat window (FR-OVL-3): a dark royal court, with a near-black panel, ivory ink,
// thin aged-gold lines, crimson buttons and the bundled book face. One place for every colour and
// size, so the contrast figures in docs/architecture.md stay true.
namespace curia::ui {

// The size of the letters: the em of the text, in logical pixels before the display's content
// scale. ImGui is given the font size that makes the em this big (FontSet::heightPerEm).
inline constexpr float kTextEm = 14.0F;

struct FontSet {
    ImFont* regular = nullptr;
    ImFont* bold = nullptr;
    // Both bundled faces were loaded. False = ImGui's own font stands in for both (the smoke test
    // fails then).
    bool bundled = false;
    // ImGui's font size per em of the regular face, from the font's own metrics
    // (chatview/font_metrics.h): ImGui fills the size it is given with the face's ascender-to-
    // descender span, which is 1.46 em for the bundled face. 1 when the metrics could not be read
    // (the smoke test fails then for the bundled face) and for ImGui's own font.
    float heightPerEm = 1.0F;
    bool metricsRead = false;

    // The font size ImGui gets for the text (before the content scale).
    [[nodiscard]] float baseSize() const { return kTextEm * heightPerEm; }
};

// Adds the two bundled faces to the font atlas (once, after ImGui::CreateContext()). ImGui does not
// own or free the bytes: they are part of the executable.
FontSet loadFonts();

// Sets ImGui's colours and sizes, the text at fonts.baseSize(). `uiScale` is the display's
// content scale only: the renderer applies the pixel density through the framebuffer scale.
void applyTheme(float uiScale, const FontSet& fonts);

// An sRGB colour.
struct Rgb {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    ImU32 u32(std::uint8_t alpha = 255) const { return IM_COL32(r, g, b, alpha); }
    ImVec4 vec4(float alpha = 1.0F) const {
        return {static_cast<float>(r) / 255.0F, static_cast<float>(g) / 255.0F,
                static_cast<float>(b) / 255.0F, alpha};
    }
};

// The palette. Contrast of the text colours (WCAG 2 ratios, computed from these values):
//   ink on the panel 14.2, on an answer 12.2, on a question 10.2, on the input 15.1, on a notice
//   10.8, on an information 11.1; muted ink on the panel 7.8, on an answer 6.7, on the input 8.3,
//   on a question 5.6, on an information 6.1, on a notice 6.0; the error colour on an answer 7.2;
//   gold (labels, the title) on the panel 8.1, on an answer 7.0, the bar of a warning on a notice
//   6.2; button text on the accent 8.9 (hovered 6.7, pressed 11.3); a disabled button's text 4.9.
//   Not text (WCAG 1.4.11 asks for 3): the frame of the input box 5.5 against the panel and 5.8
//   against the input.
namespace palette {
inline constexpr Rgb kPanel{0x14, 0x16, 0x1C};     // the window
inline constexpr Rgb kAnswer{0x21, 0x24, 0x2D};    // an answer's card
inline constexpr Rgb kQuestion{0x2A, 0x31, 0x42};  // a question's card
inline constexpr Rgb kInput{0x0D, 0x0F, 0x14};     // the input box
inline constexpr Rgb kNotice{0x3A, 0x2A, 0x16};    // a warning notice
inline constexpr Rgb kInfo{0x22, 0x2C, 0x36};      // an informational notice
inline constexpr Rgb kInk{0xEF, 0xE3, 0xC8};       // body text
inline constexpr Rgb kMuted{0xB8, 0xA9, 0x8A};     // status, hints, notes
inline constexpr Rgb kGold{0xD0, 0xA8, 0x5C};      // labels, the title, the bar of a warning
inline constexpr Rgb kAccent{0x7A, 0x1F, 0x1A};    // buttons, the title's plaque
inline constexpr Rgb kAccentHover{0x92, 0x32, 0x2A};
inline constexpr Rgb kAccentActive{0x5E, 0x16, 0x12};
inline constexpr Rgb kOnAccent{0xF8, 0xED, 0xD3};  // button text
inline constexpr Rgb kError{0xF2, 0x9A, 0x8C};     // an error note
inline constexpr Rgb kRule{0x6E, 0x5C, 0x3A};      // divider lines, card edges, the panel's frame
inline constexpr Rgb kFrame{0xA8, 0x89, 0x4E};     // the frame of the input box and buttons
inline constexpr Rgb kDisabled{0x2B, 0x2A, 0x2B};  // a disabled button
inline constexpr Rgb kDisabledText{0xA3, 0x96, 0x7F};
}  // namespace palette

}  // namespace curia::ui
