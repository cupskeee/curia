// SPDX-License-Identifier: MIT
#include "core/account.h"

#include <algorithm>
#include <utility>

#include "core/dev_config.h"
#include "core/settings_file.h"

namespace curia {

using platform::StoreStatus;
using providers::ChatError;
using providers::ModelInfo;
using providers::ModelListResult;

namespace {

// A key copied from a web page often brings a blank or a line break along.
void trim(std::string& text) {
    constexpr const char* kBlanks = " \t\r\n";
    const std::size_t last = text.find_last_not_of(kBlanks);
    if (last == std::string::npos) {
        wipe(text);
        return;
    }
    secureZero(text.data() + last + 1, text.size() - last - 1);
    text.resize(last + 1);
    const std::size_t first = text.find_first_not_of(kBlanks);
    if (first > 0) {
        std::string rest = text.substr(first);
        wipe(text);
        text = rest;
        wipe(rest);
    }
}

}  // namespace

Account::Account(Deps deps) : deps_(std::move(deps)) {
    if (deps_.registry == nullptr) {
        deps_.registry = &SecretRegistry::instance();
    }
}

void Account::startExternal(std::string model) {
    keyState_ = KeyState::External;
    model_ = std::move(model);
}

void Account::start() {
    model_ = loadSettings(deps_.settingsFile).model;
    if (deps_.store == nullptr) {
        return;
    }
    SecretString stored;
    const StoreStatus status = deps_.store->load(stored);
    if (status == StoreStatus::NotFound) {
        return;
    }
    if (status != StoreStatus::Ok || !deps_.registry->add(stored)) {
        message_ = Message::StoreUnreadable;
        return;
    }
    key_ = std::make_shared<const SecretString>(std::move(stored));
    keyState_ = KeyState::Saved;
    if (model_.empty()) {
        ask(key_);  // a model has to be picked first
    } else {
        deps_.apply(key_, model_);
    }
}

void Account::connect(std::string&& typed) {
    trim(typed);
    if (!isUsableApiKey(typed)) {
        wipe(typed);
        message_ = Message::KeyShape;
        return;
    }
    SecretString secret(std::move(typed));
    // From here on nothing Curia writes may hold it.
    if (!deps_.registry->add(secret)) {
        message_ = Message::KeyShape;
        return;
    }
    pendingIsNew_ = true;
    ask(std::make_shared<const SecretString>(std::move(secret)));
}

void Account::refreshModels() {
    if (key_ != nullptr && models_.empty() && !busy()) {
        ask(key_);
    }
}

void Account::ask(Key key) {
    pending_ = std::move(key);
    message_ = Message::Checking;
    const std::uint64_t generation = ++generation_;
    deps_.listModels(pending_,
                     [inbox = inbox_, generation, wake = deps_.wake](ModelListResult result) {
                         {
                             const std::lock_guard<std::mutex> lock(inbox->mutex);
                             inbox->generation = generation;
                             inbox->result = std::move(result);
                         }
                         if (wake) {
                             wake();
                         }
                     });
}

bool Account::pump() {
    std::optional<ModelListResult> result;
    {
        const std::lock_guard<std::mutex> lock(inbox_->mutex);
        if (inbox_->result.has_value() && inbox_->generation == generation_) {
            result = std::move(inbox_->result);
        }
        inbox_->result.reset();
    }
    if (!result.has_value()) {
        return false;
    }
    accept(std::move(*result));
    return true;
}

void Account::accept(ModelListResult result) {
    const Key key = std::exchange(pending_, nullptr);
    const bool isNew = std::exchange(pendingIsNew_, false);
    if (key == nullptr) {
        return;
    }
    if (result.error.has_value()) {
        // A key in use stays in use: the player may just be offline.
        message_ = result.error->code == ChatError::Code::Auth      ? Message::KeyRefused
                   : result.error->code == ChatError::Code::Network ? Message::Offline
                                                                    : Message::CheckFailed;
        return;
    }
    if (result.models.empty()) {
        message_ = Message::NoModels;
        return;
    }
    models_ = std::move(result.models);
    const bool known = std::any_of(models_.begin(), models_.end(),
                                   [this](const ModelInfo& info) { return info.id == model_; });
    const bool changed = !known;
    if (changed) {
        model_ = providers::defaultModel(models_);
        saveSettings(deps_.settingsFile, Settings{model_});
    }
    message_ = Message::None;
    if (isNew) {
        const bool saved = deps_.store != nullptr && deps_.store->save(*key) == StoreStatus::Ok;
        keyState_ = saved ? KeyState::Saved : KeyState::Session;
        message_ = saved ? Message::Connected : Message::ConnectedNotSaved;
    }
    if (isNew || changed) {
        key_ = key;
        if (!deps_.apply(key_, model_)) {
            message_ = Message::CheckFailed;
        }
    }
}

void Account::selectModel(const std::string& id) {
    if (key_ == nullptr || busy() || id == model_ ||
        std::none_of(models_.begin(), models_.end(),
                     [&id](const ModelInfo& info) { return info.id == id; })) {
        return;
    }
    model_ = id;
    message_ = Message::None;
    saveSettings(deps_.settingsFile, Settings{model_});
    deps_.apply(key_, model_);
}

void Account::removeKey() {
    if (keyState_ == KeyState::None) {
        return;
    }
    if (keyState_ == KeyState::Saved && deps_.store != nullptr &&
        deps_.store->remove() == StoreStatus::Failed) {
        message_ = Message::RemoveFailed;
        return;
    }
    ++generation_;  // an answer still on its way no longer counts
    pending_.reset();
    pendingIsNew_ = false;
    key_.reset();
    models_.clear();
    keyState_ = KeyState::None;
    message_ = Message::Removed;
    deps_.clear();
}

}  // namespace curia
