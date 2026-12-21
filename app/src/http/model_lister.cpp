// SPDX-License-Identifier: MIT
#include "http/model_lister.h"

#include <string>
#include <utility>

#include "core/redact.h"
#include "providers/chat_error.h"

namespace curia::http {

using providers::ChatError;
using providers::ModelListResult;

namespace {

constexpr std::size_t kMaxBodyBytes = 1024 * 1024;

ModelListResult toResult(const Result& result, const std::string& body) {
    ModelListResult out;
    if (result.end == End::Finished && result.httpStatus >= 200 && result.httpStatus < 300 &&
        result.curlCode == 0) {
        if (auto models = providers::parseModelList(body)) {
            out.models = std::move(*models);
            return out;
        }
    } else if (result.end == End::Finished && result.httpStatus >= 400) {
        out.error =
            providers::mapHttpError(result.httpStatus, body, result.retryAfter, result.requestId);
        out.error->message = redact(out.error->message);
        return out;
    }
    ChatError error;
    error.code = result.end == End::Finished && result.httpStatus == 0 ? ChatError::Code::Network
                                                                       : ChatError::Code::Other;
    error.message = "the list of models did not arrive";
    out.error = std::move(error);
    return out;
}

}  // namespace

ModelLister::ModelLister(AuthStyle auth, AppLog* log, ClientOptions options)
    : auth_(auth), log_(log), client_(std::move(options)) {}

void ModelLister::list(const net::Endpoint& endpoint, std::shared_ptr<const SecretString> key,
                       std::function<void(ModelListResult)> done) {
    auto body = std::make_shared<std::string>();
    Request request;
    request.url = net::modelsUrl(endpoint);
    request.endpoint = endpoint;
    request.headers = makeAnthropicHeaders(auth_, std::move(key));
    for (Header& header : request.headers) {
        if (header.name == "accept") {
            header.value = "application/json";
        }
    }
    request.callbacks.onData = [body](std::string_view bytes) {
        if (body->size() + bytes.size() > kMaxBodyBytes) {
            return false;
        }
        body->append(bytes);
        return true;
    };
    request.callbacks.onComplete = [body, done = std::move(done),
                                    log = log_](const Result& result) {
        if (result.end == End::Shutdown) {
            return;
        }
        ModelListResult out = toResult(result, *body);
        if (log != nullptr) {
            log->log(AppLog::Level::Info, "models_listed",
                     {{"status", result.httpStatus},
                      {"curl", result.curlCode},
                      {"models", out.models.size()},
                      {"ok", !out.error.has_value()}});
        }
        done(std::move(out));
    };
    client_.submit(std::move(request));
}

}  // namespace curia::http
