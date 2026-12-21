// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <string>
#include <string_view>

#include "bridge/frame.h"

// Every text the chat window shows of its own, in one place. All of them follow the plain-words
// rule (FR-OVL-11, advisor/plain_words.h; a unit test checks each one): the player reads "what I
// can see", "an update from the game", "click Advisor", never Curia's internal words.
//
// Texts that come from elsewhere and are reused as they are: the error summaries
// (advisor/chat_error_text.h, advisor::kEmptyAnswerText, advisor::kNoRoomForAnswerText), the
// divider rows (curia::dividerLabel(), core/app_controller.h) and the not-configured message
// (curia::kDefaultNotConfigured, or describeNotConfigured() of core/dev_config.h, which names the
// missing variables of a development build and never a value).
namespace curia::chatview::text {

// Nothing has come from the game since Curia started: in the middle of the empty conversation, or
// in the status line once the conversation has rows. (The Advisor button's place on the game
// screen is not named: it may still move.)
inline constexpr std::string_view kNothingReadYet =
    "I can't see your realm yet. Pause CK3, then click the Advisor button in the game.";
// seenFrom(): "What I can see is from 3 October 1071."
inline constexpr std::string_view kSeenFromStart = "What I can see is from ";
inline constexpr std::string_view kSeenFromEnd = ".";
// No CK3 user folder (with its logs folder) was found, so nothing is read. On Windows and macOS
// the folder is in Documents; elsewhere (Linux, Proton) it can be in several places.
inline constexpr std::string_view kFolderNotFoundDocuments =
    "Curia can't find CK3's folder in Documents \xE2\x80\xBA Paradox Interactive \xE2\x80\xBA "
    "Crusader Kings III. Start CK3 once, then restart Curia.";
inline constexpr std::string_view kFolderNotFound =
    "Curia can't find CK3's folder (Crusader Kings III, inside Paradox Interactive). Start CK3 "
    "once, then restart Curia.";

// Notices under the status line.
inline constexpr std::string_view kUnreadable =
    "The last update from the game could not be read. Click Advisor again.";
// The mod's "Curia probes" button (a test button, mod/curia/localization).
inline constexpr std::string_view kProbe =
    "The last update came from the test button (Curia probes). Click Advisor instead.";
inline constexpr std::string_view kVersionMismatch =
    "The Curia mod in the game and this app are different versions. Update both to the same "
    "version.";
// The log-silence notices (advisor::Notice); the first one hedges, because a healthy CK3 writes
// nothing until the player clicks Advisor (advisor/README.md).
inline constexpr std::string_view kRestartCk3 =
    "No update from the game yet. Click Advisor in the game; if that does nothing, restart CK3.";
inline constexpr std::string_view kSilentSoft =
    "Nothing new has come from the game for a while. If clicking Advisor does nothing, restart "
    "CK3.";
inline constexpr std::string_view kCk3NotRunning =
    "CK3 is not running. Start it, then click Advisor in the game.";

// Next to the input box (the pause reminder is FR-OVL-10): the lead in bold ink, the rest muted.
// It names CK3's default pause key and the real order, pause first, then click Advisor, as the
// text before anything was read does (owner, 2026-10-18: once the overlay is open it may have the
// keys, and Space would then go into the input box).
inline constexpr std::string_view kPauseReminderLead = "Pause the game (Space)";
inline constexpr std::string_view kPauseReminderRest =
    " before you click Advisor: it keeps running while you type.";
inline constexpr std::string_view kInputHint =
    "Ask your advisor (Enter sends, Shift+Enter adds a line)";

// The conversation.
inline constexpr std::string_view kYou = "You";
inline constexpr std::string_view kAdvisor = "Advisor";
// While the question waits for the first word of its answer (FR-OVL-12).
inline constexpr std::string_view kThinking = "thinking...";
inline constexpr std::string_view kStopped = "Stopped.";
// The answer reached the provider's length limit (a normal end that the player should see).
inline constexpr std::string_view kCutShort =
    "The answer was cut short because it reached its length limit. Ask for a shorter answer, or "
    "ask again.";

// The title at the top of the window.
inline constexpr std::string_view kTitle = "Curia";
// Questions to click for a player who does not know what to ask (a click sends one).
inline constexpr std::array<std::string_view, 3> kSuggestions = {
    "Is my heir safe?", "Who might rebel?", "Can I afford a war?"};

// The Settings screen (FR-SET-1, the key and the model).
inline constexpr std::string_view kSettings = "Settings";
inline constexpr std::string_view kNeedsKey =
    "To ask your advisor something, add an API key in Settings.";
inline constexpr std::string_view kSettingsKey = "Anthropic API key";
inline constexpr std::string_view kKeyNone = "No key yet. Paste yours below.";
inline constexpr std::string_view kKeySaved =
    "Your key is saved in this Mac's Keychain. Paste another one to replace it.";
inline constexpr std::string_view kKeySession =
    "Your key is in use until you quit Curia; it is not saved.";
inline constexpr std::string_view kKeyExternal =
    "Curia uses the key it was started with. Paste one here to use that instead.";
inline constexpr std::string_view kKeyHint = "Paste your key";
inline constexpr std::string_view kKeyCost =
    "Anthropic charges your account for the questions you ask.";
inline constexpr std::string_view kChecking = "Checking...";
inline constexpr std::string_view kConnected = "Connected. Your advisor is ready.";
inline constexpr std::string_view kConnectedNotSaved =
    "Connected, but the key could not be saved: you will need it again next time.";
inline constexpr std::string_view kKeyRemoved = "The key was removed.";
inline constexpr std::string_view kKeyShape =
    "That does not look like a key. Copy the whole key and paste it again.";
inline constexpr std::string_view kKeyRefused =
    "Anthropic did not accept this key. Check that it is complete and still active.";
inline constexpr std::string_view kOffline =
    "Could not reach Anthropic. Check your internet connection and try again.";
inline constexpr std::string_view kCheckFailed =
    "Anthropic could not check the key right now. Try again in a moment.";
inline constexpr std::string_view kNoModels = "This key cannot use any model.";
inline constexpr std::string_view kStoreUnreadable =
    "The saved key could not be read. Paste it again, or restart Curia and allow the access.";
inline constexpr std::string_view kRemoveFailed = "The key could not be removed. Try again.";
inline constexpr std::string_view kSettingsModel = "Model";
inline constexpr std::string_view kModelLater = "You can choose one once a key is connected.";
inline constexpr std::string_view kModelNote =
    "Your next question uses this model. Bigger models cost more.";
inline constexpr std::string_view kConnect = "Connect";
inline constexpr std::string_view kPaste = "Paste";
inline constexpr std::string_view kGetKey = "Get a key";
inline constexpr std::string_view kGetKeyUrl = "https://console.anthropic.com/settings/keys";
inline constexpr std::string_view kRemoveKey = "Remove key";
inline constexpr std::string_view kDone = "Done";

// Buttons.
inline constexpr std::string_view kSend = "Send";
inline constexpr std::string_view kStop = "Stop";
inline constexpr std::string_view kRetry = "Retry";
inline constexpr std::string_view kCopy = "Copy";
inline constexpr std::string_view kCopied = "Copied";

// The tray menu (FR-OVL-6; the menu bar on macOS, the notification area on Windows): its tooltip
// and its three entries.
inline constexpr std::string_view kTrayTooltip = "Curia";
inline constexpr std::string_view kTrayShow = "Show Curia";
inline constexpr std::string_view kTrayHide = "Hide Curia";
inline constexpr std::string_view kTrayQuit = "Quit Curia";

// "What I can see is from 3 October 1071."
std::string seenFrom(const bridge::Date& date);

// Every fixed text above (the plain-words test walks them; the smoke test checks the font has
// every character of them).
inline constexpr std::array<std::string_view, 60> kAllFixedTexts = {
    kNothingReadYet,
    kSeenFromStart,
    kSeenFromEnd,
    kFolderNotFoundDocuments,
    kFolderNotFound,
    kUnreadable,
    kProbe,
    kVersionMismatch,
    kRestartCk3,
    kSilentSoft,
    kCk3NotRunning,
    kPauseReminderLead,
    kPauseReminderRest,
    kInputHint,
    kYou,
    kAdvisor,
    kThinking,
    kStopped,
    kCutShort,
    kSend,
    kStop,
    kRetry,
    kCopy,
    kCopied,
    kTrayTooltip,
    kTrayShow,
    kTrayHide,
    kTrayQuit,
    kTitle,
    kSuggestions[0],
    kSuggestions[1],
    kSuggestions[2],
    kSettings,
    kNeedsKey,
    kSettingsKey,
    kKeyNone,
    kKeySaved,
    kKeySession,
    kKeyExternal,
    kKeyHint,
    kKeyCost,
    kChecking,
    kConnected,
    kConnectedNotSaved,
    kKeyRemoved,
    kKeyShape,
    kKeyRefused,
    kOffline,
    kCheckFailed,
    kNoModels,
    kStoreUnreadable,
    kRemoveFailed,
    kSettingsModel,
    kModelLater,
    kModelNote,
    kConnect,
    kPaste,
    kGetKey,
    kRemoveKey,
    kDone,
};

}  // namespace curia::chatview::text
