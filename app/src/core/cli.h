// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "providers/chat_types.h"

namespace curia {

// Which header carries the API key (research-notes C11). The HTTP layer maps it to its own enum.
enum class AuthMode { Bearer, XApiKey };

// What --smoke draws (--smoke-scene): the canned conversation (the default and the CI test), the
// same conversation with the notices on top (not configured, unreadable, the test button), or the
// window before anything has come from the game. The last frame is what --screenshot saves.
enum class SmokeScene : std::uint8_t { Conversation, Notices, Start, Settings };

// Where the chat is drawn (--window): the overlay panel that floats over CK3, also over its
// Fullscreen Space (macOS only: the recipe of docs/architecture.md section 5.2), or a normal window
// that stays on top of other windows (the companion window of FR-OVL-8, the only kind on Windows
// and Linux, and the macOS fallback).
enum class WindowKind : std::uint8_t { Overlay, Plain };

// Who gets the keys when the overlay panel is shown from the game, the hot key or the tray
// (--overlay-focus; the show at start-up never asks for them): Key makes the panel the key window
// without activating Curia, meant to let the player type at once (the default; whether the keys
// then reach the panel and not CK3 is the E6 check of the M4 testing, not verified yet); Click
// only puts it in front (the behaviour verified in M2: the first click on the panel takes the
// keys); Activate also makes Curia the active app (the escalation if Key does not route the
// keys).
enum class OverlayFocus : std::uint8_t { Key, Click, Activate };

const char* toString(WindowKind kind) noexcept;
const char* toString(OverlayFocus focus) noexcept;

// The overlay panel exists on this OS (macOS). Elsewhere --window overlay, --overlay-focus and
// --overlay are usage errors.
#if defined(__APPLE__)
inline constexpr bool kOverlayPanelSupported = true;
#else
inline constexpr bool kOverlayPanelSupported = false;
#endif

struct CliOptions {
    bool showHelp = false;
    bool showVersion = false;
    // Open a window, draw the canned conversation (ui/smoke_run.h) with the software renderer,
    // print CURIA_SMOKE_OK, exit.
    bool smoke = false;
    // --smoke only: save the last frame as a BMP file here (empty = no screenshot).
    std::string screenshotPath;
    // --smoke only: the window's size in logical pixels (--window-size WxH); 0 = the default.
    int windowWidth = 0;
    int windowHeight = 0;
    // --smoke only: --smoke-scene conversation|notices|start|settings.
    SmokeScene smokeScene = SmokeScene::Conversation;
    bool smokeSceneGiven = false;
    // Run the normal event loop for N seconds and verify that no frames are drawn while idle.
    int idleSeconds = 0;
    // --overlay, with --smoke or --idle-test (macOS): draw in the overlay panel instead of the
    // plain window (focus Click, no hot key, no tray, placed on the pointer's display).
    bool overlay = false;
    // The chat window (no mode flag): --window overlay|plain. parseCli() fills in the default when
    // the flag is absent (Overlay where the panel exists, else Plain); --smoke and --idle-test get
    // Overlay only with --overlay. windowGiven says whether the flag was on the command line.
    WindowKind window = WindowKind::Plain;
    bool windowGiven = false;
    // The overlay panel only: --overlay-focus key|click|activate (Key unless given; always Click
    // with --smoke and --idle-test, which never ask for the keyboard).
    OverlayFocus overlayFocus = OverlayFocus::Key;
    bool overlayFocusGiven = false;
    // --selftest-hotkey (macOS): installs the hot key's handler without taking the key, sends it a
    // synthetic hot-key event after the installing function has returned and checks that the
    // event reached the SDL queue (and that nothing arrives after it was removed). No window.
    bool selftestHotkey = false;
    // Headless mode (no SDL, no window): tail this log file and print one JSON object per event.
    // Empty = not in this mode.
    std::string watchLogPath;
    // --watch-log: read the file from its first byte instead of attaching at its end.
    bool fromStart = false;
    // --watch-log: exit 0 after this many complete frames; 0 = not given.
    int maxFrames = 0;
    // --watch-log: stop after this many seconds; 0 = not given (runWatchLog applies its default).
    int timeoutSeconds = 0;

    // Headless chat (no SDL, no window): read the game's log like the app does, take the newest
    // complete frame (or --frame; both need --from-start: without it the log is tailed from its
    // end and the run has no snapshot until the game writes one), and answer questions typed as
    // commands on stdin. One JSON
    // object per line on stdout. See core/headless_chat.h.
    bool headlessChat = false;
    // --log: the game's debug.log to read (headless chat, and the chat window instead of the one
    // found in CK3's folder).
    std::string logPath;
    // --frame: use the snapshot with this number instead of the newest one (needs --from-start).
    std::optional<int> frameSnap;
    // --max-tokens: the answer limit; 0 = the default (4096).
    int maxTokens = 0;
    // --show-thinking: ask the provider to include the model's reasoning text (shown as a
    // separate event kind; the chat view never shows it).
    bool showThinking = false;

    // The owner's preflight (needs the network): key, model, TLS, sign-in header, a tiny
    // completion and, with --cache-probe, whether the prompt cache works.
    bool checkApi = false;
    bool cacheProbe = false;

    // True if no mode flag was given: the chat window runs.
    [[nodiscard]] bool windowMode() const {
        return !smoke && idleSeconds == 0 && watchLogPath.empty() && !headlessChat && !checkApi &&
               !selftestHotkey;
    }
    // The chat is drawn in the overlay panel (the chat window, --smoke or --idle-test).
    [[nodiscard]] bool usesPanel() const { return window == WindowKind::Overlay; }

    // Shared by headless chat and --check-api.
    // --effort default|low|medium|high|xhigh|max and --thinking adaptive|between_tools|disabled:
    // sent as the request's output_config.effort and thinking.type. Without --effort the effort is
    // Curia's default (providers::kDefaultEffort, D22); "--effort default" sends none (Default),
    // so the model's own default applies. Without --thinking none is sent (Default). No secret in
    // them, so they work in every build. A model that does not support a value answers HTTP 400.
    providers::Effort effort = providers::kDefaultEffort;
    providers::Thinking thinking = providers::Thinking::Default;
    // Whether --effort / --thinking was given (the reports say whether a setting is Curia's
    // default or the flag's, and the flags need a mode that sends requests).
    bool effortGiven = false;
    bool thinkingGiven = false;
    // --test-endpoint http://127.0.0.1:PORT: a mock server (development builds only; the rules
    // are net/endpoint_policy.h). Empty = the real service. Also in the chat window, with the
    // same rules, like --auth and --log-dir.
    std::string testEndpoint;
    AuthMode auth = AuthMode::Bearer;
    // --log-dir: the folder of the app's own log (curia.log); empty = the platform default.
    std::string appLogDir;

    // Test-only timing, meaningful only in a build with CURIA_ENABLE_DEV_ENV (the headless modes
    // refuse them otherwise): thresholds of the log-silence detectors and the polling intervals,
    // in milliseconds, so that the end-to-end tests do not wait for the real ones.
    std::optional<int> armedWaitMs;
    std::optional<int> armSnapshotAgeMs;
    std::optional<int> passiveSilenceMs;
    std::optional<int> tickMs;
    std::optional<int> pollMs;
    // Throws an exception inside the headless chat after the first answer text, to prove that the
    // fatal-error path prints nothing secret (same build rule).
    bool selftestThrow = false;

    // True if any of the test-only options was given.
    bool hasTestOnlyOptions() const {
        return armedWaitMs.has_value() || armSnapshotAgeMs.has_value() ||
               passiveSilenceMs.has_value() || tickMs.has_value() || pollMs.has_value() ||
               selftestThrow;
    }
};

// Parses command-line arguments. Returns false and sets `error` on invalid input.
bool parseCli(int argc, const char* const* argv, CliOptions& out, std::string& error);
// The same as if the overlay panel did (or did not) exist on this OS, so that the rules of both
// cases are tested on every OS.
bool parseCli(int argc, const char* const* argv, CliOptions& out, std::string& error,
              bool overlayPanelSupported);

std::string_view cliUsage();

}  // namespace curia
