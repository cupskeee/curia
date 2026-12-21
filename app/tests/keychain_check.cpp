// SPDX-License-Identifier: MIT
// The real macOS Keychain, with a made-up secret under a name of its own (never Curia's item).
// Opt-in like the window tests (CURIA_GUI_TESTS, on in CI): it writes to the user's login Keychain
// and cleans up. A plain program: it needs the real home folder, unlike the unit tests.
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

#include "platform/secret_store.h"

using curia::SecretString;
using curia::platform::StoreStatus;

namespace {

int failures = 0;

void expect(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    failures += ok ? 0 : 1;
}

SecretString make(std::string text) {
    return SecretString(std::move(text));
}

}  // namespace

int main() {
    const auto store = curia::platform::createSecretStore("io.github.cupskeee.curia.test");
    if (store == nullptr) {
        std::puts("FAIL no store on this system");
        return 1;
    }
    store->remove();
    SecretString out;
    expect(store->load(out) == StoreStatus::NotFound, "nothing stored at first");
    expect(store->remove() == StoreStatus::NotFound, "nothing to remove");
    expect(store->save(make("sk-ant-FAKE-keychain-one")) == StoreStatus::Ok, "save");
    expect(store->load(out) == StoreStatus::Ok && out.size() == 24 && out.contains("-one"),
           "load what was saved");
    expect(store->save(make("sk-ant-FAKE-keychain-two!")) == StoreStatus::Ok, "replace");
    expect(store->load(out) == StoreStatus::Ok && out.size() == 25 && out.contains("-two!"),
           "load the replacement");
    expect(store->remove() == StoreStatus::Ok, "remove");
    expect(store->load(out) == StoreStatus::NotFound, "gone");
    return failures == 0 ? 0 : 1;
}
