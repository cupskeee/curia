// SPDX-License-Identifier: MIT
#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "core/account.h"
#include "core/settings_file.h"
#include "providers/model_list.h"

using namespace curia;
using Message = Account::Message;
using KeyState = Account::KeyState;
using platform::StoreStatus;
using providers::ChatError;
using providers::ModelInfo;
using providers::ModelListResult;

namespace {

const std::string kKey = "sk-ant-FAKE-account-test-0001";

struct FakeStore final : platform::SecretStore {
    StoreStatus save(const SecretString& secret) override {
        if (broken) {
            return StoreStatus::Failed;
        }
        value = std::string(secret.reveal());
        return StoreStatus::Ok;
    }
    StoreStatus load(SecretString& out) override {
        if (broken) {
            return StoreStatus::Failed;
        }
        if (value.empty()) {
            return StoreStatus::NotFound;
        }
        std::string copy = value;
        out = SecretString(std::move(copy));
        return StoreStatus::Ok;
    }
    StoreStatus remove() override {
        if (broken) {
            return StoreStatus::Failed;
        }
        value.clear();
        return StoreStatus::Ok;
    }
    std::string value;
    bool broken = false;
};

struct Rig {
    explicit Rig(bool withStore = true) {
        const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = std::filesystem::temp_directory_path() / ("curia-account-" + std::to_string(unique));
        remake(withStore);
    }
    ~Rig() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
    Rig(const Rig&) = delete;
    Rig& operator=(const Rig&) = delete;

    // A new Account over the same store and file: a restart of Curia.
    void remake(bool withStore = true) {
        Account::Deps deps;
        deps.store = withStore ? &store : nullptr;
        deps.settingsFile = dir / "settings.json";
        deps.registry = &registry;
        deps.listModels = [this](Account::Key key, Account::ListDone callback) {
            ++lists;
            listed = std::move(key);
            done = std::move(callback);
        };
        deps.apply = [this](const Account::Key& key, const std::string& model) {
            applied.push_back(std::string(key->reveal()) + " " + model);
            return true;
        };
        deps.clear = [this] { ++cleared; };
        deps.wake = [this] { ++woken; };
        account = std::make_unique<Account>(std::move(deps));
    }

    void answer(std::vector<ModelInfo> models) {
        done(ModelListResult{std::move(models), std::nullopt});
        CHECK(account->pump());
    }
    void fail(ChatError::Code code) {
        ModelListResult result;
        result.error = ChatError{};
        result.error->code = code;
        done(std::move(result));
        CHECK(account->pump());
    }

    std::filesystem::path dir;
    FakeStore store;
    SecretRegistry registry;
    std::unique_ptr<Account> account;
    Account::Key listed;
    Account::ListDone done;
    std::vector<std::string> applied;
    int lists = 0;
    int cleared = 0;
    int woken = 0;
};

std::vector<ModelInfo> twoModels() {
    return {{"mock-model-2", "Two", "2"}, {"mock-sonnet-1", "One", "1"}};
}

}  // namespace

TEST_CASE("account: a new key is checked, saved and used; a restart needs no network") {
    Rig rig;
    rig.account->start();
    CHECK(rig.account->keyState() == KeyState::None);
    CHECK(rig.lists == 0);

    std::string typed = "  " + kKey + "\n";
    rig.account->connect(std::move(typed));
    CHECK(typed.empty());  // NOLINT(bugprone-use-after-move): wiped, not only moved from
    CHECK(rig.account->busy());
    CHECK(rig.store.value.empty());  // not kept before the service accepted it
    CHECK(rig.applied.empty());
    CHECK((rig.registry.redact("x " + kKey) == "x [redacted]"));

    rig.answer(twoModels());
    CHECK(rig.woken == 1);
    CHECK(rig.account->message() == Message::Connected);
    CHECK(rig.account->keyState() == KeyState::Saved);
    CHECK((rig.store.value == kKey));
    CHECK((rig.account->model() == "mock-sonnet-1"));
    CHECK((rig.applied == std::vector<std::string>{kKey + " mock-sonnet-1"}));

    std::ifstream file(rig.dir / "settings.json");
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
    CHECK(text.find("mock-sonnet-1") != std::string::npos);
    CHECK(text.find("FAKE") == std::string::npos);

    rig.remake();
    rig.account->start();
    CHECK(rig.account->keyState() == KeyState::Saved);
    CHECK(rig.applied.size() == 2);
    CHECK(rig.lists == 1);
}

TEST_CASE("account: a refused key is not kept, and the key in use stays") {
    Rig rig;
    rig.account->connect(std::string(kKey));
    rig.fail(ChatError::Code::Auth);
    CHECK(rig.account->message() == Message::KeyRefused);
    CHECK(rig.account->keyState() == KeyState::None);
    CHECK(rig.store.value.empty());

    rig.account->connect(std::string(kKey));
    rig.answer(twoModels());
    rig.account->connect("sk-ant-FAKE-another-key-0002");
    rig.fail(ChatError::Code::Network);
    CHECK(rig.account->message() == Message::Offline);
    CHECK((rig.store.value == kKey));
    CHECK(rig.applied.size() == 1);
    // The old key is still the one the account works with.
    rig.account->selectModel("mock-model-2");
    CHECK((rig.applied.back() == kKey + " mock-model-2"));
}

TEST_CASE("account: text that cannot be a key never leaves the computer") {
    Rig rig;
    for (const char* text : {"", "   ", "short", "two words in it", "caf\xC3\xA9-caf\xC3\xA9"}) {
        rig.account->connect(std::string(text));
        CHECK(rig.account->message() == Message::KeyShape);
    }
    CHECK(rig.lists == 0);
}

TEST_CASE("account: without a store the key lasts for this run only") {
    Rig rig(false);
    rig.account->start();
    rig.account->connect(std::string(kKey));
    rig.answer(twoModels());
    CHECK(rig.account->keyState() == KeyState::Session);
    CHECK(rig.account->message() == Message::ConnectedNotSaved);
    CHECK(rig.applied.size() == 1);
}

TEST_CASE("account: a store that refuses") {
    Rig rig;
    rig.store.broken = true;
    rig.account->start();
    CHECK(rig.account->message() == Message::StoreUnreadable);
    rig.account->connect(std::string(kKey));
    rig.answer(twoModels());
    CHECK(rig.account->keyState() == KeyState::Session);

    rig.store.broken = false;
    rig.account->connect(std::string(kKey));
    rig.answer(twoModels());
    REQUIRE(rig.account->keyState() == KeyState::Saved);
    rig.store.broken = true;
    rig.account->removeKey();
    CHECK(rig.account->message() == Message::RemoveFailed);
    CHECK(rig.account->keyState() == KeyState::Saved);  // it says so: the key is still there
    CHECK(rig.cleared == 0);
}

TEST_CASE("account: removing the key, also while a check is on its way") {
    Rig rig;
    rig.account->connect(std::string(kKey));
    rig.answer(twoModels());
    rig.account->connect("sk-ant-FAKE-another-key-0002");
    const Account::ListDone late = rig.done;
    rig.account->removeKey();
    CHECK(rig.account->keyState() == KeyState::None);
    CHECK(rig.store.value.empty());
    CHECK(rig.cleared == 1);
    late(ModelListResult{twoModels(), std::nullopt});
    CHECK_FALSE(rig.account->pump());
    CHECK(rig.account->keyState() == KeyState::None);
    CHECK(rig.applied.size() == 1);
}

TEST_CASE("account: a remembered model that is gone is replaced") {
    Rig rig;
    rig.account->connect(std::string(kKey));
    rig.answer(twoModels());
    rig.remake();
    rig.account->start();
    rig.account->refreshModels();
    rig.answer({{"mock-model-3", "Three", "3"}});
    CHECK((rig.account->model() == "mock-model-3"));
    CHECK((rig.applied.back() == kKey + " mock-model-3"));
    rig.account->selectModel("not-in-the-list");
    CHECK((rig.account->model() == "mock-model-3"));
}

TEST_CASE("model list: order, names, unusable entries") {
    const auto models = providers::parseModelList(
        R"({"data":[{"id":"old","display_name":"Old","created_at":"2024-01-01T00:00:00Z"},
            {"id":"new","created_at":"2025-01-01T00:00:00Z"},
            {"id":"bad id"},{"id":7},"x"],"has_more":false})");
    REQUIRE(models.has_value());
    REQUIRE(models->size() == 2);
    CHECK(((*models)[0].id == "new"));
    CHECK(((*models)[0].name == "new"));
    CHECK(((*models)[1].name == "Old"));
    CHECK((providers::defaultModel(*models) == "new"));
    CHECK(providers::defaultModel({}).empty());
    for (const char* text : {"", "[]", "{}", R"({"data":3})", "<html>"}) {
        CHECK_FALSE(providers::parseModelList(text).has_value());
    }
}

TEST_CASE("settings file: missing, damaged and foreign files give the defaults") {
    Rig rig;
    const std::filesystem::path file = rig.dir / "deep" / "settings.json";
    CHECK(loadSettings(file).model.empty());
    CHECK(loadSettings({}).model.empty());
    CHECK_FALSE(saveSettings({}, Settings{"m"}));
    REQUIRE(saveSettings(file, Settings{"mock-model-1"}));
    CHECK((loadSettings(file).model == "mock-model-1"));
    for (const char* text : {"", "nonsense", "[1]", R"({"model": 4})", R"({"model": "a b"})"}) {
        std::ofstream(file, std::ios::trunc) << text;
        CHECK(loadSettings(file).model.empty());
    }
}
