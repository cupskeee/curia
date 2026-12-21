// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "core/secret.h"

namespace curia::platform {

enum class StoreStatus : std::uint8_t {
    Ok,
    NotFound,
    // The store refused or failed (the player pressed Deny, no store service, a full disk).
    Failed,
};

// The operating system's store for secrets (FR-SET-2). Holds one secret, the API key. The key is
// never written anywhere else. UI thread only; a call may wait for a system dialog.
class SecretStore {
public:
    virtual ~SecretStore() = default;
    // Replaces what is stored.
    virtual StoreStatus save(const SecretString& secret) = 0;
    virtual StoreStatus load(SecretString& out) = 0;
    // NotFound when there was nothing to remove.
    virtual StoreStatus remove() = 0;
};

inline constexpr std::string_view kSecretService = "io.github.cupskeee.curia";

// macOS: the login Keychain, under `service` (tests use another name). Null where Curia has no
// store yet (Windows and Linux): a key then lasts until Curia quits (D11).
std::unique_ptr<SecretStore> createSecretStore(std::string service = std::string(kSecretService));

}  // namespace curia::platform
