#pragma once
#include <pvm/logging/LogConfig.hpp>
#include <pvm/sbell/SbellClient.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <functional>
namespace pvm {
// Structured failure information for the interactive frontend; CLI exit codes
// remain unchanged. Never infer authentication state from diagnostic strings.
struct CommandOutcome {
    bool authenticationRequired = false;
    bool cancelled = false;
};

struct ExecutionOptions {
    bool debug = false, noLog = false, shell = false, exactCommand = false;
    std::size_t queryConcurrency = SbellClient::defaultQueryConcurrency;
    std::string sessionId;
    InventorySink* inventory = nullptr;
    PromptReader* prompts = nullptr;
};

// One command transaction. The shell loop owns prompt/history/navigation; this
// function owns validation, logging, authentication and backend dispatch.
// Brief:
// Parses global options (--no-log, --debug, --query-concurrency) from the argument list.
//
// Algorithm:
// 1. Loops while args is non-empty.
// 2. When args[0] is "--no-log", sets options.noLog = true and removes the arg.
// 3. When args[0] is "--debug", sets options.debug = true and removes the arg.
// 4. When args[0] is "--query-concurrency":
//    - Requires a second arg that is a single digit '1'..'6'.
//    - Sets options.queryConcurrency and removes both args.
//    - Returns false when the value is missing or invalid.
// 5. Stops at the first non-option arg and returns true.
//
// Parameters:
// - args: The argument words (modified in place: options are removed).
// - options: The ExecutionOptions to update.
//
// Returns:
// - true when all options parsed successfully, false on invalid --query-concurrency value.
//
// Errors:
// - None (returns false on invalid value).
//
// Side Effects:
// - Modifies args and options.
//
// Dependencies:
// - None.
bool parseGlobalOptions(Words& args, ExecutionOptions& options);

// Brief:
// Executes one command transaction: validates, logs, authenticates, dispatches to backend.
//
// Algorithm:
// 1. Initializes outcome to default if provided.
// 2. Copies defaults into options.
// 3. Parses global options; when invalid, sets error to global options usage.
// 4. Normalizes args unless exactCommand.
// 5. Prepares the logger.
// 6. Starts a "command" log span.
// 7. When there's an error or validation fails: shows the error and sets code = 2.
// 8. When a local callback is provided: calls it.
// 9. When args[0] is "help": runs help or shows contextual help.
// 10. When args[0] is "logs" or "config": delegates to LoggingCommand::run().
// 11. When args[0] is "logout": clears inventory, clears token, prints message, sets code = 0.
// 12. When args[0] is "refresh": calls refresh() to reload inventory.
// 13. When args[0] is "shell": shows shellAlreadyActive error, sets code = 2.
// 14. Otherwise: when args[0] is "login", clears inventory; then delegates to CliApp::run().
// 15. Finishes the command log span with success or failed.
// 16. Catches ProcessInterrupted -> code = 128 + signal, shows exception.
// 17. Catches ActionCancelled -> outcome->cancelled = true, shows exception.
// 18. Catches TokenUnavailable -> outcome->authenticationRequired = true, shows error.
// 19. Catches SessionExpired -> outcome->authenticationRequired = true, shows error.
// 20. Catches BackendFailure -> shows exception.
// 21. Catches std::exception -> shows exception.
// 22. Closes the logger.
// 23. Returns the exit code.
//
// Parameters:
// - args: The command argument words.
// - settings: The LogSettings for logging configuration.
// - defaults: The default ExecutionOptions (optional).
// - local: An optional local callback for shell-internal commands.
// - outcome: Optional output for structured failure information.
//
// Returns:
// - The exit code (0 = success, 1 = error, 2 = usage error, 128+signal = signal).
//
// Errors:
// - Catches and handles ProcessInterrupted, ActionCancelled, TokenUnavailable,
//   SessionExpired, BackendFailure, and std::exception.
//
// Side Effects:
// - Initializes and closes the logger.
// - May clear inventory and token.
// - May spawn sbell processes via CliApp.
//
// Dependencies:
// - parseGlobalOptions(), CommandCatalog::validate(), CommandCatalog::normalize(),
//   CommandCatalog::label(), LoggingCommand::run(), TokenStore::clear(),
//   CliApp, HelpCommand, Error::globalOptionsUsage(), Error::show(),
//   Error::showException(), Logger::instance().
int executeCommand(Words args, const LogSettings& settings, const ExecutionOptions& defaults = {},
                   const std::function<int()>& local = {}, CommandOutcome* outcome = nullptr);

// Brief:
// Records a session start/end event in the log.
//
// Algorithm:
// 1. Prepares the logger.
// 2. Logs an Info event with the given event name.
// 3. Closes the logger.
//
// Parameters:
// - event: The event name (e.g. "shell.started", "shell.finished").
// - settings: The LogSettings for logging configuration.
// - options: The ExecutionOptions (for session id).
//
// Returns:
// - Nothing.
//
// Errors:
// - None (logger failures are handled internally).
//
// Side Effects:
// - Writes a session event to the log file.
//
// Dependencies:
// - prepareLogger(), Logger::instance(), Logger::event(), Logger::close().
void recordSessionEvent(const char* event, const LogSettings& settings,
                        const ExecutionOptions& options);
} // namespace pvm
