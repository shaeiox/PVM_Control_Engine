#include <pvm/shell/CommandHistory.hpp>
#include <pvm/shell/LineEditor.hpp>
#include <pvm/shell/InputParser.hpp>
#include <pvm/core/Error.hpp>
#include <linenoise.h>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <poll.h>
#include <signal.h>
#include <stdexcept>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
namespace pvm {
namespace {
volatile sig_atomic_t pending = 0, resized = 0;
void signalHandler(int number) {
    if (number == SIGWINCH)
        resized = 1;
    else if (!pending)
        pending = number;
}
const LineEditor::Completer* activeCompleter = nullptr;
linenoiseState* activeEditor = nullptr;
CommandHistory* activeHistory = nullptr;
const char* historyNavigation(const char* buffer, size_t length, int previous, size_t* outLength) {
    // No exception may cross the C callback boundary. Preserve draft bytes,
    // including invalid pasted input, so recall cannot silently truncate it.
    try {
        if (!activeHistory) return nullptr;
        const auto* entry = previous ? activeHistory->previous(std::string(buffer, length))
                                     : activeHistory->next();
        if (!entry) return nullptr;
        *outLength = entry->size();
        return entry->data();
    } catch (...) { return nullptr; }
}
// Suppress repeated menus only while input and cursor are unchanged. Cleared
// on each edit key/read, not a process-wide history of previously seen inputs.
std::string lastCompletionDisplay;
bool completionInvoked = false;
void completion(const char*, linenoiseCompletions* output) {
    // C callback boundary: no C++ exception may unwind through the editor.
    try {
        if (!activeCompleter || !activeEditor || activeEditor->pos != activeEditor->len ||
            activeEditor->overflowed)
            return;
        completionInvoked = true;
        // Preserve embedded NUL/control bytes for parser rejection. A C-string
        // prefix must never turn a malformed paste into an executable command.
        std::string line(activeEditor->buf, activeEditor->len);
        auto parsed = InputParser::parse(line, true);
        if (!parsed.error.empty())
            return;
        if (parsed.trailingSpace || parsed.words.empty()) {
            parsed.words.push_back("");
            parsed.starts.push_back(line.size());
        }
        auto result = (*activeCompleter)(parsed.words);
        auto prefix = parsed.words.back();
        std::string replacement;
        if (result.values.size() == 1 && !(result.commandComplete && prefix.empty()))
            replacement = result.values[0];
        else if (result.values.size() > 1) {
            replacement = result.values.front();
            for (const auto& value : result.values) {
                std::size_t n = 0;
                while (n < replacement.size() && n < value.size() && replacement[n] == value[n])
                    ++n;
                replacement.resize(n);
            }
            // Never split a UTF-8 codepoint in a common prefix.
            while (!replacement.empty() && !InputParser::safeText(replacement))
                replacement.pop_back();
            if (replacement.size() <= prefix.size())
                replacement.clear();
        }
        std::string displayInput = line;
        if (!replacement.empty()) {
            std::string completed =
                line.substr(0, parsed.starts.back()) + InputParser::quote(replacement);
            if (result.values.size() == 1)
                completed += ' ';
            if (completed.size() <= InputParser::maxLineBytes) {
                linenoiseAddCompletion(output, completed.c_str());
                displayInput = completed;
            }
        }
        std::string display = result.notice;
        if (result.values.size() > 1 || !result.notice.empty()) {
            for (const auto& value : result.values)
                display += "\n  " + InputParser::quote(value);
        }
        const auto displayKey = displayInput + "\n" + display;
        if (!display.empty() && displayKey != lastCompletionDisplay) {
            // Leave a visual copy of the input above the notice/menu. This
            // does not submit it or add it to history; the same buffer is
            // redrawn below and remains editable.
            if (linenoisePreserveLine(activeEditor) < 0)
                return;
            lastCompletionDisplay = displayKey;
            if (!result.notice.empty())
                Error::showOnTerminal(result.notice);
            for (const auto& value : result.values)
                std::cout << "  " << InputParser::quote(value) << "\r\n";
            std::cout.flush();
            linenoiseShow(activeEditor);
        }
    } catch (...) { /* Completion is advisory; leave the typed input unchanged. */
    }
}
struct EditGuard {
    linenoiseState& state;
    bool finished = false;
    ~EditGuard() {
        if (!finished)
            linenoiseEditAbort(&state);
        linenoiseEditStop(&state);
        activeCompleter = nullptr;
        activeEditor = nullptr;
        activeHistory = nullptr;
    }
};
struct TerminalRestore {
    termios settings{};
    bool valid = false;
    TerminalRestore() {
        valid = ::tcgetattr(STDIN_FILENO, &settings) == 0;
    }
    ~TerminalRestore() {
        if (valid)
            ::tcsetattr(STDIN_FILENO, TCSANOW, &settings);
    }
};
} // namespace
struct LineEditor::Signals {
    const int numbers[4] = {SIGINT, SIGTERM, SIGHUP, SIGWINCH};
    struct sigaction old[4]{};
    std::size_t installed = 0;
    Signals() {
        pending = resized = 0;
        struct sigaction action{};
        action.sa_handler = signalHandler;
        ::sigemptyset(&action.sa_mask);
        for (int number : numbers) {
            if (::sigaction(number, &action, &old[installed])) {
                for (std::size_t i = 0; i < installed; ++i)
                    ::sigaction(numbers[i], &old[i], nullptr);
                throw std::runtime_error(Error::cannotInstallTerminalHandlers());
            }
            ++installed;
        }
    }
    ~Signals() {
        for (std::size_t i = 0; i < installed; ++i)
            ::sigaction(numbers[i], &old[i], nullptr);
    }
};
LineEditor::LineEditor(CommandHistory& history) : signals_(new Signals), history_(history) {
    linenoiseSetMultiLine(1);
    linenoiseSetCompletionCallback(completion);
    linenoiseSetHistoryCallback(historyNavigation);
}
LineEditor::~LineEditor() {
    linenoiseSetCompletionCallback(nullptr);
    linenoiseSetHistoryCallback(nullptr);
    delete signals_;
}
int LineEditor::pendingSignal() {
    return pending;
}
void LineEditor::clearInterrupt() {
    pending = 0;
}
ReadLine LineEditor::read(const std::string& prompt, const Completer& completer) {
    TerminalRestore saved;
    char buffer[InputParser::maxLineBytes + 1];
    linenoiseState state{};
    activeCompleter = &completer;
    activeEditor = &state;
    activeHistory = &history_;
    history_.resetNavigation();
    if (linenoiseEditStart(&state, STDIN_FILENO, STDOUT_FILENO, buffer, sizeof(buffer),
                           prompt.c_str()) < 0) {
        activeCompleter = nullptr;
        activeEditor = nullptr;
        activeHistory = nullptr;
        throw std::runtime_error(Error::cannotStartEditor());
    }
    lastCompletionDisplay.clear();
    ReadLine result{ReadState::End, "", 0};
    EditGuard guard{state};
    while (true) {
        if (pending) {
            result = {ReadState::Interrupted, "", pending};
            break;
        }
        if (resized) {
            resized = 0;
            struct winsize size{};
            if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col) {
                linenoiseHide(&state);
                state.cols = size.ws_col;
                linenoiseShow(&state);
            }
        }
        pollfd fd{STDIN_FILENO, POLLIN, 0};
        int ready = ::poll(&fd, 1, -1);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (fd.revents & POLLNVAL)
            break;
        errno = 0;
        const std::string before(state.buf, state.len);
        const auto position = state.pos;
        completionInvoked = false;
        char* line = linenoiseEditFeed(&state);
        if (!completionInvoked &&
            (before != std::string(state.buf, state.len) || position != state.pos))
            lastCompletionDisplay.clear();
        if (line == linenoiseEditMore)
            continue;
        if (line) {
            result = {state.overflowed ? ReadState::TooLong : ReadState::Line,
                      std::string(state.buf, state.len), 0};
            linenoiseFree(line);
            guard.finished = true;
        } else if (errno == EAGAIN) {
            result.state = ReadState::Cancelled;
            guard.finished = true;
        } else if (errno == ENOENT) {
            result.state = ReadState::End;
            guard.finished = true;
        } else if (pending)
            result = {ReadState::Interrupted, "", pending};
        break;
    }
    return result;
}
std::string LineEditor::readPrompt(const std::string& prompt, bool secret) {
    // Canonical terminal input, not the command editor: no history, no Tab,
    // and no buffer containing the password passed to a completion callback.
    TerminalRestore saved;
    if (!saved.valid)
        throw std::runtime_error(Error::promptRequiresTerminal());
    termios mode = saved.settings;
    mode.c_lflag |= ICANON | ISIG;
    if (secret)
        mode.c_lflag &= ~ECHO;
    if (::tcsetattr(STDIN_FILENO, TCSANOW, &mode))
        throw std::runtime_error(Error::cannotConfigurePrompt());
    // Backend object names may appear in confirmation text, not terminal codes.
    std::string safePrompt = prompt;
    for (char& c : safePrompt)
        if (static_cast<unsigned char>(c) < 32 || c == 127)
            c = '?';
    std::cout << safePrompt << std::flush;
    std::string line;
    bool overflow = false;
    while (true) {
        if (pending) {
            ::tcflush(STDIN_FILENO, TCIFLUSH);
            std::cout << '\n';
            if (pending == SIGINT) {
                pending = 0;
                throw ActionCancelled();
            }
            throw ProcessInterrupted(pending);
        }
        char c;
        ssize_t n = ::read(STDIN_FILENO, &c, 1);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (secret)
                std::cout << '\n';
            throw ActionCancelled();
        }
        if (c == '\n')
            break;
        const auto limit = secret ? InputParser::maxLineBytes : 64;
        if (line.size() < limit)
            line += c;
        else
            overflow = true;
    }
    if (secret)
        std::cout << '\n';
    if (overflow)
        throw ActionCancelled();
    return line;
}
} // namespace pvm
