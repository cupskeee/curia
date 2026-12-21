// SPDX-License-Identifier: MIT
#include "ui/settings_panel.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cstring>
#include <string>

#include "chatview/view_text.h"
#include "core/secret.h"
#include "ui/widgets.h"

namespace curia::ui {

namespace text = chatview::text;

namespace {

void zero(ImVector<char>& buffer) {
    if (buffer.Data != nullptr) {
        secureZero(buffer.Data, static_cast<std::size_t>(buffer.Capacity));
    }
    buffer.clear();
}

void wrapped(std::string_view value, Rgb colour) {
    ImGui::PushStyleColor(ImGuiCol_Text, colour.vec4());
    ImGui::PushTextWrapPos(0.0F);
    ImGui::TextUnformatted(value.data(), value.data() + value.size());
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
}

void heading(ImFont* bold, std::string_view value) {
    ImGui::PushFont(bold, 0.0F);
    wrapped(value, palette::kGold);
    ImGui::PopFont();
}

std::string_view keyStateText(Account::KeyState state) {
    switch (state) {
    case Account::KeyState::Saved:
        return text::kKeySaved;
    case Account::KeyState::Session:
        return text::kKeySession;
    case Account::KeyState::External:
        return text::kKeyExternal;
    case Account::KeyState::None:
        break;
    }
    return text::kKeyNone;
}

}  // namespace

void SettingsPanel::open() {
    open_ = true;
    focusKey_ = account_.keyState() == Account::KeyState::None;
    account_.refreshModels();
}

void SettingsPanel::close() {
    open_ = false;
    forgetTypedKey();
}

void SettingsPanel::forgetTypedKey() {
    secureZero(typed_.data(), typed_.size());
    ImGuiContext* context = ImGui::GetCurrentContext();
    if (context == nullptr) {
        return;
    }
    // ImGui edits a copy of the text and keeps it after the editing ends.
    if ((context->InputTextState.Flags & ImGuiInputTextFlags_Password) != 0) {
        if (context->ActiveId == context->InputTextState.ID) {
            ImGui::ClearActiveID();
        }
        zero(context->InputTextState.TextA);
        zero(context->InputTextState.TextToRevertTo);
        zero(context->InputTextState.CallbackTextBackup);
        context->InputTextState.ID = 0;
        context->InputTextState.TextLen = 0;
        context->InputTextState.TextSrc = nullptr;
        zero(context->InputTextDeactivatedState.TextA);
        context->InputTextDeactivatedState.ID = 0;
    }
}

void SettingsPanel::connect() {
    std::string key(typed_.data());
    forgetTypedKey();
    account_.connect(std::move(key));  // wipes it
}

void SettingsPanel::pasteKey() {
    char* clip = SDL_GetClipboardText();
    if (clip == nullptr) {
        return;
    }
    const std::size_t length = std::strlen(clip);
    forgetTypedKey();
    if (length < typed_.size()) {
        std::memcpy(typed_.data(), clip, length);
    }
    secureZero(clip, length);
    SDL_free(clip);
}

void SettingsPanel::drawKey() {
    const ImGuiStyle& style = ImGui::GetStyle();
    heading(fonts_.bold, text::kSettingsKey);
    wrapped(keyStateText(account_.keyState()), palette::kInk);

    const std::string connectLabel(text::kConnect);
    const std::string pasteLabel(text::kPaste);
    const float connectWidth =
        ImGui::CalcTextSize(connectLabel.c_str()).x + 3.0F * style.FramePadding.x;
    const float pasteWidth =
        ImGui::CalcTextSize(pasteLabel.c_str()).x + 2.0F * style.FramePadding.x;
    const float field = std::max(1.0F, ImGui::GetContentRegionAvail().x - connectWidth -
                                           pasteWidth - 2.0F * style.ItemSpacing.x);
    if (focusKey_) {
        ImGui::SetKeyboardFocusHere();
        focusKey_ = false;
    }
    ImGui::SetNextItemWidth(field);
    const std::string hint(text::kKeyHint);
    const bool entered = ImGui::InputTextWithHint(
        "##key", hint.c_str(), typed_.data(), typed_.size(),
        ImGuiInputTextFlags_Password | ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_NoUndoRedo | ImGuiInputTextFlags_CharsNoBlank);
    ImGui::SameLine();
    if (quietButton(pasteLabel, !account_.busy(), pasteWidth) && !account_.busy()) {
        pasteKey();
    }
    ImGui::SameLine();
    const bool ready = typed_[0] != '\0' && !account_.busy();
    if (accentButton(connectLabel, ready, ImVec2(connectWidth, 0.0F)) || (entered && ready)) {
        connect();
    }
    drawMessage();

    if (quietButton(std::string(text::kGetKey))) {
        SDL_OpenURL(std::string(text::kGetKeyUrl).c_str());
    }
    const Account::KeyState state = account_.keyState();
    if (state == Account::KeyState::Saved || state == Account::KeyState::Session) {
        ImGui::SameLine();
        if (quietButton(std::string(text::kRemoveKey))) {
            forgetTypedKey();
            account_.removeKey();
        }
    }
    wrapped(text::kKeyCost, palette::kMuted);
}

void SettingsPanel::drawMessage() const {
    using Message = Account::Message;
    switch (account_.message()) {
    case Message::None:
        return;
    case Message::Checking:
        return wrapped(text::kChecking, palette::kMuted);
    case Message::Connected:
        return wrapped(text::kConnected, palette::kInk);
    case Message::ConnectedNotSaved:
        return wrapped(text::kConnectedNotSaved, palette::kInk);
    case Message::Removed:
        return wrapped(text::kKeyRemoved, palette::kInk);
    case Message::KeyShape:
        return wrapped(text::kKeyShape, palette::kError);
    case Message::KeyRefused:
        return wrapped(text::kKeyRefused, palette::kError);
    case Message::Offline:
        return wrapped(text::kOffline, palette::kError);
    case Message::CheckFailed:
        return wrapped(text::kCheckFailed, palette::kError);
    case Message::NoModels:
        return wrapped(text::kNoModels, palette::kError);
    case Message::StoreUnreadable:
        return wrapped(text::kStoreUnreadable, palette::kError);
    case Message::RemoveFailed:
        return wrapped(text::kRemoveFailed, palette::kError);
    }
}

void SettingsPanel::drawModel() {
    heading(fonts_.bold, text::kSettingsModel);
    const auto& models = account_.models();
    if (models.empty()) {
        wrapped(account_.model().empty() ? std::string_view(text::kModelLater)
                                         : std::string_view(account_.model()),
                palette::kMuted);
        return;
    }
    std::string current = account_.model();
    for (const providers::ModelInfo& info : models) {
        if (info.id == account_.model()) {
            current = info.name;
        }
    }
    std::string chosen;
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##model", current.c_str())) {
        for (const providers::ModelInfo& info : models) {
            const bool selected = info.id == account_.model();
            if (ImGui::Selectable((info.name + "##" + info.id).c_str(), selected)) {
                chosen = info.id;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    if (!chosen.empty()) {
        account_.selectModel(chosen);
    }
    wrapped(text::kModelNote, palette::kMuted);
}

bool SettingsPanel::draw() {
    const float gap = ImGui::GetFontSize() * 0.6F;
    drawKey();
    ImGui::Dummy(ImVec2(0.0F, gap));
    drawModel();
    ImGui::Dummy(ImVec2(0.0F, gap));
    return accentButton(std::string(text::kDone), true, ImVec2(ImGui::GetFontSize() * 5.0F, 0.0F));
}

}  // namespace curia::ui
