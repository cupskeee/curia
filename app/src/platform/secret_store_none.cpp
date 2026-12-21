// SPDX-License-Identifier: MIT
// Windows (Credential Manager) and Linux (libsecret) come later in M5.
#include "platform/secret_store.h"

namespace curia::platform {

std::unique_ptr<SecretStore> createSecretStore(std::string /*service*/) {
    return nullptr;
}

}  // namespace curia::platform
