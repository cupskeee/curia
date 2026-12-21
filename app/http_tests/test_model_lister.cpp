// SPDX-License-Identifier: MIT
#include <doctest/doctest.h>

#include <future>
#include <memory>
#include <string>
#include <utility>

#include "http/model_lister.h"
#include "net/endpoint_policy.h"

using namespace curia;
using providers::ChatError;
using providers::ModelListResult;

namespace {

ModelListResult listFrom(const net::Endpoint& endpoint) {
    http::ModelLister lister(http::AuthStyle::Bearer);
    auto result = std::make_shared<std::promise<ModelListResult>>();
    std::future<ModelListResult> future = result->get_future();
    lister.list(endpoint,
                std::make_shared<const SecretString>(std::string("sk-ant-FAKE-lister-0001")),
                [result](ModelListResult value) { result->set_value(std::move(value)); });
    REQUIRE((future.wait_for(std::chrono::seconds(20)) == std::future_status::ready));
    return future.get();
}

}  // namespace

TEST_CASE("model lister: an endpoint that is not Anthropic's gets nothing") {
    net::Endpoint endpoint;
    endpoint.url = "https://example.test/v1/messages";
    endpoint.host = "example.test";
    const ModelListResult result = listFrom(endpoint);
    REQUIRE(result.error.has_value());
    CHECK((result.error->code == ChatError::Code::Other));
}

#if defined(CURIA_ENABLE_DEV_ENV)
TEST_CASE("model lister: nobody answers") {
    // Port 9 (discard) on this machine: refused at once.
    net::Endpoint endpoint;
    std::string error;
    const SecretString key(std::string("sk-ant-FAKE-lister-0001"));
    REQUIRE(net::makeEndpoint("http://127.0.0.1:9", &key, endpoint, error));
    const ModelListResult result = listFrom(endpoint);
    REQUIRE(result.error.has_value());
    CHECK((result.error->code == ChatError::Code::Network));
}
#endif
