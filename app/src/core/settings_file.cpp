// SPDX-License-Identifier: MIT
#include "core/settings_file.h"

#include <fstream>
#include <iterator>
#include <system_error>

#include <nlohmann/json.hpp>

#include "core/dev_config.h"

namespace curia {

std::filesystem::path defaultSettingsFile() {
#if defined(_WIN32)
    const std::filesystem::path base = platform::getEnvPath(L"APPDATA", "APPDATA");
    return base.empty() ? base : base / "Curia" / "settings.json";
#else
    const std::string home = platform::getEnv("HOME");
#if defined(__APPLE__)
    return home.empty() ? std::filesystem::path()
                        : std::filesystem::path(home) / "Library" / "Application Support" /
                              "Curia" / "settings.json";
#else
    const std::string config = platform::getEnv("XDG_CONFIG_HOME");
    if (!config.empty() && config.front() == '/') {
        return std::filesystem::path(config) / "curia" / "settings.json";
    }
    return home.empty() ? std::filesystem::path()
                        : std::filesystem::path(home) / ".config" / "curia" / "settings.json";
#endif
#endif
}

Settings loadSettings(const std::filesystem::path& file) {
    Settings settings;
    constexpr std::uintmax_t kMaxBytes = 64 * 1024;
    std::error_code ec;
    if (file.empty() || !std::filesystem::is_regular_file(file, ec) ||
        std::filesystem::file_size(file, ec) > kMaxBytes || ec) {
        return settings;
    }
    std::ifstream in(file, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const nlohmann::json body = nlohmann::json::parse(text, nullptr, false);
    if (body.is_object()) {
        const auto model = body.find("model");
        if (model != body.end() && model->is_string() &&
            isUsableModelId(model->get_ref<const std::string&>())) {
            settings.model = model->get<std::string>();
        }
    }
    return settings;
}

bool saveSettings(const std::filesystem::path& file, const Settings& settings) {
    if (file.empty()) {
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::filesystem::path fresh = file;
    fresh += ".new";
    {
        std::ofstream out(fresh, std::ios::binary | std::ios::trunc);
        out << nlohmann::json{{"model", settings.model}}.dump(2) << '\n';
        out.close();
        if (!out) {
            std::filesystem::remove(fresh, ec);
            return false;
        }
    }
    std::filesystem::rename(fresh, file, ec);
    return !ec;
}

}  // namespace curia
