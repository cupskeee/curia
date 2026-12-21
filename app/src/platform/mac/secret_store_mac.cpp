// SPDX-License-Identifier: MIT
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "platform/secret_store.h"

namespace curia::platform {

namespace {

struct Release {
    void operator()(CFTypeRef value) const {
        if (value != nullptr) {
            CFRelease(value);
        }
    }
};
template <class Ref> using Owned = std::unique_ptr<std::remove_pointer_t<Ref>, Release>;

Owned<CFStringRef> makeString(std::string_view text) {
    return Owned<CFStringRef>(
        CFStringCreateWithBytes(nullptr, reinterpret_cast<const UInt8*>(text.data()),
                                static_cast<CFIndex>(text.size()), kCFStringEncodingUTF8, 0U));
}

// The bytes stay in the caller's SecretString: CoreFoundation neither copies nor frees them.
Owned<CFDataRef> viewOf(std::string_view bytes) {
    return Owned<CFDataRef>(
        CFDataCreateWithBytesNoCopy(nullptr, reinterpret_cast<const UInt8*>(bytes.data()),
                                    static_cast<CFIndex>(bytes.size()), kCFAllocatorNull));
}

StoreStatus toStatus(OSStatus status) {
    if (status == errSecSuccess) {
        return StoreStatus::Ok;
    }
    return status == errSecItemNotFound ? StoreStatus::NotFound : StoreStatus::Failed;
}

// A generic password in the login Keychain. The Keychain ties an item to the signature of the app
// that made it: an ad-hoc signed build has a new one after every rebuild, and macOS then asks the
// player to allow the access (research-notes A27).
class KeychainStore final : public SecretStore {
public:
    explicit KeychainStore(std::string_view service)
        : service_(makeString(service)), account_(makeString("anthropic-api-key")) {}

    StoreStatus save(const SecretString& secret) override {
        const Owned<CFDataRef> value = viewOf(secret.reveal());
        const Owned<CFMutableDictionaryRef> item = query();
        if (value == nullptr || item == nullptr) {
            return StoreStatus::Failed;
        }
        const Owned<CFMutableDictionaryRef> change = dictionary();
        CFDictionarySetValue(change.get(), kSecValueData, value.get());
        const OSStatus updated = SecItemUpdate(item.get(), change.get());
        if (updated != errSecItemNotFound) {
            return toStatus(updated);
        }
        const Owned<CFStringRef> label = makeString("Curia API key");
        CFDictionarySetValue(item.get(), kSecAttrLabel, label.get());
        CFDictionarySetValue(item.get(), kSecValueData, value.get());
        return toStatus(SecItemAdd(item.get(), nullptr));
    }

    StoreStatus load(SecretString& out) override {
        const Owned<CFMutableDictionaryRef> item = query();
        if (item == nullptr) {
            return StoreStatus::Failed;
        }
        CFDictionarySetValue(item.get(), kSecReturnData, kCFBooleanTrue);
        CFDictionarySetValue(item.get(), kSecMatchLimit, kSecMatchLimitOne);
        CFTypeRef found = nullptr;
        const OSStatus status = SecItemCopyMatching(item.get(), &found);
        const Owned<CFTypeRef> holder(found);
        if (status != errSecSuccess) {
            return toStatus(status);
        }
        if (found == nullptr || CFGetTypeID(found) != CFDataGetTypeID()) {
            return StoreStatus::Failed;
        }
        const auto* data = static_cast<CFDataRef>(found);
        std::string bytes(reinterpret_cast<const char*>(CFDataGetBytePtr(data)),
                          static_cast<std::size_t>(CFDataGetLength(data)));
        out = SecretString(std::move(bytes));  // wipes `bytes`
        return StoreStatus::Ok;
    }

    StoreStatus remove() override {
        const Owned<CFMutableDictionaryRef> item = query();
        return item == nullptr ? StoreStatus::Failed : toStatus(SecItemDelete(item.get()));
    }

private:
    static Owned<CFMutableDictionaryRef> dictionary() {
        return Owned<CFMutableDictionaryRef>(CFDictionaryCreateMutable(
            nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    }

    [[nodiscard]] Owned<CFMutableDictionaryRef> query() const {
        Owned<CFMutableDictionaryRef> item = dictionary();
        if (service_ == nullptr || account_ == nullptr || item == nullptr) {
            return nullptr;
        }
        CFDictionarySetValue(item.get(), kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(item.get(), kSecAttrService, service_.get());
        CFDictionarySetValue(item.get(), kSecAttrAccount, account_.get());
        return item;
    }

    Owned<CFStringRef> service_;
    Owned<CFStringRef> account_;
};

}  // namespace

std::unique_ptr<SecretStore> createSecretStore(std::string service) {
    return std::make_unique<KeychainStore>(service);
}

}  // namespace curia::platform
