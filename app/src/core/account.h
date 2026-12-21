// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "core/redact.h"
#include "core/secret.h"
#include "platform/secret_store.h"
#include "providers/model_list.h"

namespace curia {

// The player's account with the service, behind the Settings screen: the API key and the model.
// Pure logic: the store, the network and the provider come in as functions, so tests use fakes.
//
// A new key is checked first (it must be able to list the models) and only then kept, in the
// operating system's store if there is one, else until Curia quits. UI thread only, except that
// the answer of `listModels` may arrive on any thread: it waits in an inbox for pump().
class Account {
public:
    using Key = std::shared_ptr<const SecretString>;
    using ListDone = std::function<void(providers::ModelListResult)>;

    struct Deps {
        // Null = no store: the key lasts until Curia quits.
        platform::SecretStore* store = nullptr;
        // Empty = the model is not remembered.
        std::filesystem::path settingsFile;
        std::function<void(Key, ListDone)> listModels;
        // Starts using this key and model. False if they were refused.
        std::function<bool(Key, const std::string& model)> apply;
        // Stops using the service (the key was removed).
        std::function<void()> clear;
        // Called when a result is waiting in the inbox (any thread).
        std::function<void()> wake;
        SecretRegistry* registry = nullptr;  // null = the process-wide one
    };

    enum class KeyState : std::uint8_t {
        None,
        // In the operating system's store.
        Saved,
        // In memory only: no store, or it refused.
        Session,
        // Given from outside when Curia was started (the development variables).
        External,
    };
    enum class Message : std::uint8_t {
        None,
        Checking,
        Connected,
        ConnectedNotSaved,
        Removed,
        KeyShape,
        KeyRefused,
        Offline,
        CheckFailed,
        NoModels,
        StoreUnreadable,
        RemoveFailed,
    };

    explicit Account(Deps deps);

    // Start-up. Curia already has a key from outside: the store is not asked.
    void startExternal(std::string model);
    // Start-up: reads the stored key and the remembered model and starts using them.
    void start();

    // Checks a key the player typed. The text is wiped, whatever happens.
    void connect(std::string&& typed);
    // Asks for the list of models again, if there is a key of our own and no list yet.
    void refreshModels();
    void selectModel(const std::string& id);
    void removeKey();

    // Handles a result that arrived; true if something changed.
    bool pump();

    [[nodiscard]] KeyState keyState() const { return keyState_; }
    [[nodiscard]] Message message() const { return message_; }
    [[nodiscard]] bool busy() const { return message_ == Message::Checking; }
    [[nodiscard]] const std::vector<providers::ModelInfo>& models() const { return models_; }
    [[nodiscard]] const std::string& model() const { return model_; }

private:
    struct Inbox {
        std::mutex mutex;
        std::uint64_t generation = 0;
        std::optional<providers::ModelListResult> result;
    };

    void ask(Key key);
    void accept(providers::ModelListResult result);

    Deps deps_;
    KeyState keyState_ = KeyState::None;
    Message message_ = Message::None;
    // The key in use; null for none and for an external one.
    Key key_;
    // The key being checked, and whether it is new (not in use yet).
    Key pending_;
    bool pendingIsNew_ = false;
    std::vector<providers::ModelInfo> models_;
    std::string model_;
    std::uint64_t generation_ = 0;
    std::shared_ptr<Inbox> inbox_ = std::make_shared<Inbox>();
};

}  // namespace curia
