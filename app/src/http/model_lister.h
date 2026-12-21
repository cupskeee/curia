// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>

#include "core/app_log.h"
#include "core/secret.h"
#include "http/anthropic_provider.h"
#include "http/http_client.h"
#include "net/endpoint_policy.h"
#include "providers/model_list.h"

namespace curia::http {

// Asks the service which models a key may use (D4). It costs nothing, so it is also how Settings
// checks a new key.
class ModelLister {
public:
    explicit ModelLister(AuthStyle auth, AppLog* log = nullptr, ClientOptions options = {});

    // `done` runs once on the net thread; not at all once the lister is being destroyed.
    void list(const net::Endpoint& endpoint, std::shared_ptr<const SecretString> key,
              std::function<void(providers::ModelListResult)> done);

private:
    AuthStyle auth_;
    AppLog* log_;
    HttpClient client_;
};

}  // namespace curia::http
