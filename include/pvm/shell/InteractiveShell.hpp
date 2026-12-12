#pragma once
#include <pvm/cli/CommandEngine.hpp>
namespace pvm {
class InteractiveShell {
  public:
    // Brief:
    // Runs the interactive command shell loop.
    //
    // Algorithm:
    // 1. Creates CommandHistory, LineEditor, and CompletionCache.
    // 2. Sets execution options for shell mode with the cache as inventory sink and editor as prompt reader.
    // 3. Records a "shell.started" session event.
    // 4. Loops until the user quits:
    //    a. Checks if the token has changed; if so, clears cache and history.
    //    b. Periodically probes the session with whoami to verify authentication.
    //    c. If not logged in, prompts for username and runs login until authenticated or cancelled.
    //    d. Reads a line from the editor with tab completion.
    //    e. Handles Cancelled, Interrupted, End, TooLong, and Line states.
    //    f. Records the line in history.
    //    g. Parses the input via InputParser.
    //    h. Handles help/?/commands requests.
    //    i. Handles local commands (enter, exit, end, quit, cache, history).
    //    j. Routes commands through CommandCatalog and executeCommand.
    //    k. Updates authentication state based on the outcome.
    // 5. Records a "shell.finished" session event.
    // 6. Returns the exit code.
    //
    // Parameters:
    // - settings: The LogSettings for configuring logging.
    // - options: Execution options (debug, no-log, concurrency, etc.).
    //
    // Returns:
    // - The shell exit code (0 for normal quit, 128+signal for signal termination).
    //
    // Errors:
    // - May throw on unrecoverable errors, which are caught and reported within the loop.
    //
    // Side Effects:
    // - Reads from stdin and writes to stdout via the terminal.
    // - Spawns sbell processes for whoami and login.
    // - Modifies the token file on login/logout.
    // - Records session events in the log.
    //
    // Dependencies:
    // - CommandHistory, LineEditor, CompletionCache, CommandCatalog,
    //   executeCommand(), TokenStore, SbellClient, Logger.
    static int run(const LogSettings& settings, ExecutionOptions options);
};
} // namespace pvm
