// SPDX-License-Identifier: MIT
#pragma once

#include <array>

#include "core/account.h"
#include "ui/theme.h"

// The Settings screen, in place of the conversation: the API key and the model (FR-SET-1, first
// part). The typed key lives in one buffer here, which is zeroed as soon as it was handed over or
// the screen closes; ImGui's own copies of it are zeroed too. UI thread only.
namespace curia::ui {

class SettingsPanel {
public:
    SettingsPanel(Account& account, FontSet fonts) : account_(account), fonts_(fonts) {}
    ~SettingsPanel() { forgetTypedKey(); }
    SettingsPanel(const SettingsPanel&) = delete;
    SettingsPanel& operator=(const SettingsPanel&) = delete;

    void open();
    void close();
    [[nodiscard]] bool isOpen() const { return open_; }

    // Draws into the current ImGui window. True when the player is done.
    bool draw();

private:
    void drawKey();
    void drawModel();
    void drawMessage() const;
    void connect();
    void pasteKey();
    void forgetTypedKey();

    Account& account_;
    FontSet fonts_;
    bool open_ = false;
    bool focusKey_ = false;
    // One byte more than the longest key, for the terminator.
    std::array<char, 4097> typed_{};
};

}  // namespace curia::ui
