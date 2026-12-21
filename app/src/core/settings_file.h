// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <string>

#include "platform/env.h"

namespace curia {

// The settings that are not secret (FR-SET-3), a small JSON file in the per-user configuration
// folder. The API key is never here: it lives in the operating system's store.
struct Settings {
    std::string model;
};

// ~/Library/Application Support/Curia, %APPDATA%\Curia or $XDG_CONFIG_HOME/curia (else ~/.config),
// plus settings.json. Empty when the home folder is not known.
std::filesystem::path defaultSettingsFile();

// A missing, damaged or foreign file gives the defaults.
Settings loadSettings(const std::filesystem::path& file);
// Writes a new file beside the old one and swaps them. False on failure (the old file stays).
bool saveSettings(const std::filesystem::path& file, const Settings& settings);

}  // namespace curia
