#pragma once
#include <pvm/core/PromptReader.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <functional>
#include <string>
namespace pvm {
class CommandHistory;
enum class ReadState { Line, Cancelled, End, Interrupted, TooLong };
struct ReadLine {
    ReadState state;
    std::string text;
    int signal = 0;
};
// Only this adapter depends on linenoise. There is one editor per CLI process.
class LineEditor : public PromptReader {
  public:
    using Completer = std::function<CompletionResult(const Words&)>;
    // Brief:
    // Constructs a LineEditor backed by linenoise, connected to a CommandHistory.
    //
    // Algorithm:
    // 1. Creates a Signals object that installs signal handlers for SIGINT, SIGTERM, SIGHUP, SIGWINCH.
    // 2. Configures linenoise for multiline input.
    // 3. Sets the completion and history navigation callbacks.
    //
    // Parameters:
    // - history: The CommandHistory to use for Up/Down navigation.
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - Throws std::runtime_error if signal handlers cannot be installed (Error::cannotInstallTerminalHandlers()).
    //
    // Side Effects:
    // - Installs process-wide signal handlers.
    // - Configures global linenoise callbacks.
    //
    // Dependencies:
    // - CommandHistory, Signals, linenoise.
    explicit LineEditor(CommandHistory& history);
    // Brief:
    // Destructs the LineEditor, removing signal handlers and linenoise callbacks.
    //
    // Algorithm:
    // 1. Clears linenoise completion and history callbacks.
    // 2. Deletes the Signals object (which restores old signal handlers).
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Removes signal handlers.
    // - Clears global linenoise callbacks.
    //
    // Dependencies:
    // - linenoise, Signals.
    ~LineEditor();
    // Brief:
    // Reads one line of input using the linenoise editor with completion.
    //
    // Algorithm:
    // 1. Saves terminal attributes for restoration on exit.
    // 2. Starts the linenoise editor with the given prompt and completer.
    // 3. Loops:
    //    a. If a signal is pending, returns Interrupted.
    //    b. If the terminal was resized, updates the editor dimensions.
    //    c. Polls stdin for input.
    //    d. Feeds input to linenoiseEditFeed().
    //    e. When linenoise returns a complete line, returns it as a Line (or TooLong if overflowed).
    //    f. On EOF, returns End. On cancellation, returns Cancelled.
    //
    // Parameters:
    // - prompt: The prompt text to display.
    // - completer: A callback that provides completion suggestions for the current input.
    //
    // Returns:
    // - A ReadLine with the state, text, and optional signal number.
    //
    // Errors:
    // - Throws std::runtime_error if the editor cannot be started (Error::cannotStartEditor()).
    //
    // Side Effects:
    // - Reads from stdin and writes to stdout via linenoise.
    // - Temporarily changes terminal state.
    //
    // Dependencies:
    // - linenoise, CommandHistory, InputParser, CompletionCache.
    ReadLine read(const std::string& prompt, const Completer& completer);
    // Brief:
    // Reads a line of input from the terminal (used for passwords and usernames).
    //
    // Algorithm:
    // 1. Saves terminal attributes for restoration on exit.
    // 2. Throws if the terminal is not available.
    // 3. Sets terminal to canonical mode with signals; disables echo when secret is true.
    // 4. Sanitizes the prompt (replaces control characters with '?').
    // 5. Displays the prompt and reads characters one at a time:
    //    - On signal, throws ActionCancelled (SIGINT) or ProcessInterrupted (other signals).
    //    - On EOF or read error, throws ActionCancelled.
    //    - On newline, breaks and returns the line.
    //    - Enforces a line length limit (64 for normal, maxLineBytes for secret).
    // 6. Restores terminal settings and returns the line.
    //
    // Parameters:
    // - prompt: The text to display before reading input.
    // - secret: When true, disables echo (used for passwords).
    //
    // Returns:
    // - The string entered by the user.
    //
    // Errors:
    // - Throws std::runtime_error when the terminal is unavailable or prompt configuration fails.
    // - Throws ActionCancelled on EOF, signal, or overflow.
    // - Throws ProcessInterrupted on non-INT signals.
    //
    // Side Effects:
    // - Reads from stdin.
    // - Temporarily changes terminal echo and canonical mode settings.
    //
    // Dependencies:
    // - termios, Error::promptRequiresTerminal(), Error::cannotConfigurePrompt(),
    //   ActionCancelled, ProcessInterrupted.
    std::string readPrompt(const std::string& prompt, bool secret) override;
    // Brief:
    // Returns the pending signal number (if any).
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - The pending signal number, or 0 if none.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static int pendingSignal();
    // Brief:
    // Clears the pending signal flag.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Resets the pending signal to 0.
    //
    // Dependencies:
    // - None.
    static void clearInterrupt();

  private:
    struct Signals;
    Signals* signals_;
    CommandHistory& history_;
};
} // namespace pvm
