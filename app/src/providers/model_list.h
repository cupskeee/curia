// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "providers/chat_types.h"

namespace curia::providers {

struct ModelInfo {
    std::string id;
    // What the player reads; the id when the service gives no name.
    std::string name;
    std::string createdAt;
};

// The answer of the models endpoint, newest first; entries with an unusable id are left out.
// Nullopt if the body is not such an answer.
std::optional<std::vector<ModelInfo>> parseModelList(std::string_view json);

// The model to start with (D21: the Sonnet tier): the newest whose id names that tier, else the
// newest. Empty for an empty list.
std::string defaultModel(const std::vector<ModelInfo>& models);

struct ModelListResult {
    std::vector<ModelInfo> models;
    // Set when the list did not arrive.
    std::optional<ChatError> error;
};

}  // namespace curia::providers
