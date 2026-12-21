// SPDX-License-Identifier: MIT
#include "providers/model_list.h"

#include <algorithm>
#include <utility>

#include <nlohmann/json.hpp>

#include "core/dev_config.h"

namespace curia::providers {

namespace {

constexpr std::size_t kMaxModels = 200;
constexpr std::size_t kMaxNameBytes = 80;

std::string textField(const nlohmann::json& object, const char* key) {
    const auto found = object.find(key);
    return found != object.end() && found->is_string() ? found->get<std::string>() : std::string();
}

bool plainName(const std::string& name) {
    return !name.empty() && name.size() <= kMaxNameBytes &&
           std::all_of(name.begin(), name.end(), [](char c) { return c >= 0x20 && c < 0x7F; });
}

}  // namespace

std::optional<std::vector<ModelInfo>> parseModelList(std::string_view json) {
    const nlohmann::json body = nlohmann::json::parse(json, nullptr, false);
    if (!body.is_object()) {
        return std::nullopt;
    }
    const auto data = body.find("data");
    if (data == body.end() || !data->is_array()) {
        return std::nullopt;
    }
    std::vector<ModelInfo> models;
    for (const nlohmann::json& entry : *data) {
        if (!entry.is_object() || models.size() >= kMaxModels) {
            continue;
        }
        ModelInfo info{textField(entry, "id"), textField(entry, "display_name"),
                       textField(entry, "created_at")};
        if (!isUsableModelId(info.id)) {
            continue;
        }
        if (!plainName(info.name)) {
            info.name = info.id;
        }
        models.push_back(std::move(info));
    }
    // ISO 8601 times sort as text.
    std::stable_sort(models.begin(), models.end(), [](const ModelInfo& a, const ModelInfo& b) {
        return a.createdAt > b.createdAt;
    });
    return models;
}

std::string defaultModel(const std::vector<ModelInfo>& models) {
    const auto tier = std::find_if(models.begin(), models.end(), [](const ModelInfo& info) {
        return info.id.find("sonnet") != std::string::npos;
    });
    if (tier != models.end()) {
        return tier->id;
    }
    return models.empty() ? std::string() : models.front().id;
}

}  // namespace curia::providers
