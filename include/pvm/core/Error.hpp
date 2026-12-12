#pragma once
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <iosfwd>
#include <pvm/core/Identifiable.hpp>

namespace pvm {
// All PCE-owned diagnostic wording lives in src/core/Error.cpp. Search a method
// name to find its producers. Builders have no I/O: validation/completion can
// inspect them safely. Only presentation boundaries call show()/showException().
namespace Error {

// Brief:
// Writes a diagnostic message followed by a newline to std::cerr.
//
// Algorithm:
// 1. Appends a newline to the message.
// 2. Writes the result to std::cerr.
//
// Parameters:
// - message: The diagnostic text to display.
//
// Returns:
// - Nothing.
//
// Errors:
// - None.
//
// Side Effects:
// - Writes to standard error.
//
// Dependencies:
// - std::cerr.
void show(std::string_view message);

// Brief:
// Writes a diagnostic message followed by a newline to a given output stream.
//
// Algorithm:
// 1. Writes the message to the stream.
// 2. Writes a newline to the stream.
//
// Parameters:
// - message: The diagnostic text to display.
// - output: The output stream to write to.
//
// Returns:
// - Nothing.
//
// Errors:
// - None (stream errors are not checked).
//
// Side Effects:
// - Writes to the given output stream.
//
// Dependencies:
// - The provided std::ostream.
void show(std::string_view message, std::ostream& output);

// Brief:
// Writes a diagnostic message to the terminal with carriage returns before newlines.
//
// Algorithm:
// 1. Iterates over each character of the message.
// 2. Emits '\r' before each '\n' (the line editor is in raw mode).
// 3. Emits the character itself.
// 4. Emits a final "\r\n".
//
// Parameters:
// - message: The diagnostic text to display.
//
// Returns:
// - Nothing.
//
// Errors:
// - None.
//
// Side Effects:
// - Writes to standard output.
//
// Dependencies:
// - std::cout.
void showOnTerminal(std::string_view message);

// Brief:
// Displays an exception's message as a diagnostic error.
//
// Algorithm:
// 1. Wraps the exception's what() text with "Error: " prefix via exceptionMessage().
// 2. Shows the result using show().
//
// Parameters:
// - error: The exception object to display.
//
// Returns:
// - Nothing.
//
// Errors:
// - None.
//
// Side Effects:
// - Writes to standard error.
//
// Dependencies:
// - exceptionMessage().
void showException(const std::exception& error);

// Brief:
// Writes a "logging unavailable" warning directly to stderr without allocating or throwing.
//
// Algorithm:
// 1. Gets the warning message from loggingUnavailableWarning().
// 2. Writes it to STDERR_FILENO using write().
//
// Parameters:
// - None.
//
// Returns:
// - Nothing.
//
// Errors:
// - None. Marked noexcept.
//
// Side Effects:
// - Writes to standard error.
//
// Dependencies:
// - loggingUnavailableWarning().
void showLoggingUnavailable() noexcept;

// Authentication and sessions

// Brief:
// Returns the message for an interrupted sbell operation.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string explaining the operation outcome may be unknown.
//
// Errors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* processInterrupted() noexcept;

// Brief:
// Returns the message for a user-cancelled action.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Action aborted.".
//
// Errors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* actionCancelled() noexcept;

// Brief:
// Returns the message shown when no session token is available.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string telling the user to run 'pce login'.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* notLoggedIn() noexcept;

// Brief:
// Returns the message shown when the session token is expired or unauthorized.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string telling the user to run 'pce login'.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* sessionExpired() noexcept;

// Brief:
// Returns the message shown when the HOME environment variable is not set.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string explaining HOME is needed to locate the token file.
//
// Errors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* homeNotSet() noexcept;

// Brief:
// Returns the message shown when token directory sync fails after replacement.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string warning that persistence after a crash is uncertain.
//
// Errors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* tokenDurabilityFailed() noexcept;

// Brief:
// Returns the message shown when the token file cannot be removed.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Cannot remove local token".\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotRemoveToken() noexcept;

// Brief:
// Returns the message shown when reading the password fails.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Failed to read password".\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* passwordReadFailed() noexcept;

// Brief:
// Returns the message shown when the login response has no <status> element.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Invalid login response".\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoginResponse() noexcept;

// Brief:
// Returns the message shown when the login response has no token element.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Token not found".\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loginTokenMissing() noexcept;

// Brief:
// Returns the message shown when the login token is empty.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Empty token".\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loginTokenEmpty() noexcept;

// Brief:
// Returns the message shown when the client token is empty.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Token is empty".\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* clientTokenEmpty() noexcept;

// Brief:
// Returns the message shown when the session probe with whoami fails.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Unable to validate session with whoami."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* sessionProbeFailed() noexcept;

// Brief:
// Returns the message shown when session validation fails but the token is retained.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string suggesting to retry the shell later.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* sessionValidationFailed() noexcept;

// Brief:
// Returns the message shown when login is required before a command can run.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string telling the user Ctrl-C or Ctrl-D cancels and exits.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loginRequired() noexcept;

// Brief:
// Returns the message shown when a username is missing or invalid.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string asking for a non-empty username without control characters.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* usernameRequired() noexcept;

// Brief:
// Returns the message shown when authentication is required.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Authentication required."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* authenticationRequired() noexcept;

// Brief:
// Returns the message shown when the session is expired or unauthorized.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "Session expired or unauthorized."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unauthorizedSession() noexcept;

// Input, command validation and completion diagnostics

// Brief:
// Returns the message shown when command history is empty.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string "History is empty."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* historyEmpty() noexcept;

// Brief:
// Returns the message shown when input exceeds 4096 bytes.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string explaining nothing was executed.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* inputTooLong() noexcept;

// Brief:
// Returns the message shown when input contains control characters or multiline text.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string explaining these are not supported.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* controlCharactersUnsupported() noexcept;

// Brief:
// Returns the message shown when shell operators are used in input.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string advising to quote literal names with special characters.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* shellOperatorsUnsupported() noexcept;

// Brief:
// Returns the message shown when a quote or escape is not closed.
//
// Parameters:
// - None.
//
// Returns:
// - A static C-string explaining nothing was executed.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unclosedInput() noexcept;

// Brief:
// Returns the message shown when too many arguments are provided (maximum 64).\n\nParameters:
// - None.
//
// Returns:
// - A static C-string with the maximum count.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* argumentLimitExceeded() noexcept;

// Brief:
// Returns the message shown when input has invalid UTF-8 or control characters.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidInputEncoding() noexcept;

// Brief:
// Returns the message shown when no command is given after global options.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "A command is required after global options."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* commandRequired() noexcept;

// Brief:
// Returns the message shown when a command is incomplete.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting to use help.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* incompleteCommand() noexcept;

// Brief:
// Returns the message shown when a command requires the interactive shell.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* interactiveCommandRequired() noexcept;

// Brief:
// Returns the message shown when an invalid concurrency value is given.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Expected concurrency value: 1..6."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* expectedConcurrency() noexcept;

// Brief:
// Returns the message shown when completion names have not been loaded.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting to run list or refresh.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* completionNamesNotLoaded() noexcept;

// Brief:
// Returns the message shown when completion suggestions are limited.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting to type a longer prefix or UUID.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* completionSuggestionsLimited() noexcept;

// Brief:
// Returns the message shown when a command is complete and ready to execute.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Command complete. Press Enter to execute."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* completionReady() noexcept;

// Brief:
// Returns the message shown when more candidates exist than can be displayed.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting to type a longer prefix.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* completionMoreCandidates() noexcept;

// Brief:
// Returns the message shown when a shell is already active or no terminal is available.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* shellAlreadyActive() noexcept;

// Brief:
// Returns the message shown when the interactive shell requires a terminal.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting script mode instead.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* shellRequiresTerminal() noexcept;

// Brief:
// Returns the CLI usage message.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Usage: pce <command> [arguments]"\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cliUsage() noexcept;

// Brief:
// Returns the help hint message.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Run 'pce help' for more information."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* helpHint() noexcept;

// Brief:
// Returns the global options usage message.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string with the --query-concurrency, --debug, --no-log usage.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* globalOptionsUsage() noexcept;

// Brief:
// Returns the login usage message.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Usage: pce login <username>"\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loginUsage() noexcept;

// Brief:
// Builds an error message requiring a command section to be entered.\n\nParameters:
// - section: The section name (e.g. "vm", "vdi").\n\nReturns:
// - A string telling the user to enter the section.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates a string.
//
// Dependencies:
// - None.
std::string commandSectionRequired(const std::string& section);

// Brief:
// Returns the message shown when no command help matches.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting to use commands to list all categories.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* noCommandHelp() noexcept;

// Brief:
// Returns the usage message for the `do` command.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Usage: do <public-command>"\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* doUsage() noexcept;

// Brief:
// Returns the usage message for `vm status`.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* vmStatusUsage() noexcept;

// Brief:
// Returns the usage message for `vm info`.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* vmInfoUsage() noexcept;

// Brief:
// Returns the usage message for `vdi status`.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* vdiStatusUsage() noexcept;

// Brief:
// Returns the usage message for `vdi template <action>`.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* vdiTemplatePowerUsage() noexcept;

// Brief:
// Returns the usage message for logging commands.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string listing logs and config usage.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingUsage() noexcept;

// Brief:
// Returns the usage message for `vm <action>`.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string listing power actions and id forms.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* vmUsage() noexcept;

// Brief:
// Returns the usage message for `vdi <action>`.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string listing power actions and id forms.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* vdiUsage() noexcept;

// Inventory and target resolution

// Brief:
// Returns the message for malformed or unsupported inventory XML.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidInventoryXml() noexcept;

// Brief:
// Returns the message for an inventory object with missing or invalid UUID/name.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidInventoryIdentity() noexcept;

// Brief:
// Returns the message for an unexpected inventory object schema.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unexpectedInventoryObject() noexcept;

// Brief:
// Returns the message when the inventory response count does not match requested families.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* inventoryResponseCountMismatch() noexcept;

// Brief:
// Returns the message when no virtual machines are found.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "No virtual machines found."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* noVirtualMachines() noexcept;

// Brief:
// Returns the message when no virtual desktops are found.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "No virtual desktops found."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* noVirtualDesktops() noexcept;

// Brief:
// Returns the message when no desktop templates are found.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "No desktop templates found."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* noDesktopTemplates() noexcept;

// Brief:
// Returns the message when an identifier is missing.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Missing identifier."\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* missingIdentifier() noexcept;

// Brief:
// Returns the message when the sbell response lacks <sball-config>.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Invalid sbell response: <sball-config> not found"\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidClusterResponse() noexcept;

// Process and terminal failures

// Brief:
// Returns the message for terminal signal handler installation failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInstallTerminalHandlers() noexcept;

// Brief:
// Returns the message for terminal editor start failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotStartEditor() noexcept;

// Brief:
// Returns the message when no terminal is available for an interactive prompt.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* promptRequiresTerminal() noexcept;

// Brief:
// Returns the message for prompt configuration failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotConfigurePrompt() noexcept;

// Brief:
// Returns the message for invalid query concurrency (not 1..6).\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidQueryConcurrency() noexcept;

// Brief:
// Returns the message for an empty sbell response.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "Empty sbell response"\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* emptyBackendResponse() noexcept;

// Brief:
// Returns the message for process interrupt handler installation failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInstallInterruptHandler() noexcept;

// Brief:
// Returns the message for process termination handler installation failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInstallTerminationHandler() noexcept;

// Brief:
// Returns the message for process hangup handler installation failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInstallHangupHandler() noexcept;

// Brief:
// Returns the message for spawn actions initialization failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInitializeSpawnActions() noexcept;

// Brief:
// Returns the message for spawn attributes initialization failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInitializeSpawnAttributes() noexcept;

// Brief:
// Returns the message for process pipe creation failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotCreateProcessPipe() noexcept;

// Brief:
// Returns the message for process descriptor allocation failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotAllocateProcessDescriptors() noexcept;

// Brief:
// Returns the message for process pipe configuration failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotConfigureProcessPipe() noexcept;

// Brief:
// Returns the message for spawn configuration failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotConfigureSpawn() noexcept;

// Brief:
// Returns the message when the sbell executable is not found in PATH.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* sbellExecutableMissing() noexcept;

// Brief:
// Returns the message for reading sbell output failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotReadProcessOutput() noexcept;

// Brief:
// Returns the message when no command is provided to the process runner.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string "No command provided"\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* processCommandMissing() noexcept;

// Brief:
// Returns the message for polling sbell output failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotPollProcessOutput() noexcept;

// Brief:
// Returns the message for an invalid sbell output descriptor.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidProcessOutputDescriptor() noexcept;

// Brief:
// Returns the message for waiting on a process failure.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotWaitForProcess() noexcept;

// Logging and configuration failures

// Brief:
// Returns the message for logging I/O unavailability.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingIoUnavailable() noexcept;

// Brief:
// Returns the warning message when logging is unavailable.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string advising to run 'pce logs status'.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingUnavailableWarning() noexcept;

// Brief:
// Returns the message for an invalid logging number.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingNumber() noexcept;

// Brief:
// Returns the message for an invalid logging limit.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingLimit() noexcept;

// Brief:
// Returns the message for an invalid logging.enabled value.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingEnabled() noexcept;

// Brief:
// Returns the message for an invalid logging.archives value.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingArchives() noexcept;

// Brief:
// Returns the message for an unknown logging configuration key.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unknownLoggingKey() noexcept;

// Brief:
// Returns the message for failure to write logging configuration.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotWriteLoggingConfig() noexcept;

// Brief:
// Returns the message for an untrusted logging configuration file.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* untrustedLoggingConfig() noexcept;

// Brief:
// Returns the message for an invalid logging directory path.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingPath() noexcept;

// Brief:
// Returns the message for an invalid logging directory.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingDirectory() noexcept;

// Brief:
// Returns the message for path traversal in the logging directory.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingPathTraversal() noexcept;

// Brief:
// Returns the message for an invalid logging level.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingLevel() noexcept;

// Brief:
// Returns the message for an invalid logging.max_bytes value.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingMaxBytes() noexcept;

// Brief:
// Returns the message when an absolute directory path is required.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* absoluteDirectoryRequired() noexcept;

// Brief:
// Returns the message when the root directory cannot be opened.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotOpenRootDirectory() noexcept;

// Brief:
// Returns the message for an unsafe directory path.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unsafeDirectoryPath() noexcept;

// Brief:
// Returns the message when the log directory is inaccessible or contains a symlink.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* logDirectoryInaccessible() noexcept;

// Brief:
// Returns the message for unsafe log directory permissions.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unsafeLogDirectoryPermissions() noexcept;

// Brief:
// Returns the message when the log directory is not writable.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* logDirectoryNotWritable() noexcept;

// Brief:
// Returns the message when the log probe cannot be removed.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotRemoveLogProbe() noexcept;

// Brief:
// Returns the message when the logging config cannot be inspected.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInspectLoggingConfig() noexcept;

// Brief:
// Returns the message when the logging config cannot be read.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotReadLoggingConfig() noexcept;

// Brief:
// Returns the message when the config directory cannot be inspected.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotInspectConfigDirectory() noexcept;

// Brief:
// Returns the message when the logging config is too large.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingConfigTooLarge() noexcept;

// Brief:
// Returns the message for an invalid logging config line.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* invalidLoggingConfigLine() noexcept;

// Brief:
// Returns the message for a duplicate logging config key.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* duplicateLoggingKey() noexcept;

// Brief:
// Returns the message when changing system logging settings requires root.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingConfigRequiresRoot() noexcept;

// Brief:
// Returns the message when the config lock cannot be opened.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotOpenConfigLock() noexcept;

// Brief:
// Returns the message when the logging config is being changed.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string suggesting to retry.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* loggingConfigBusy() noexcept;

// Brief:
// Returns the message when a temporary logging config cannot be created.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotCreateLoggingConfig() noexcept;

// Brief:
// Returns the message when a logging config cannot be persisted.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotPersistLoggingConfig() noexcept;

// Brief:
// Returns the message when a logging config cannot be replaced.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotReplaceLoggingConfig() noexcept;

// Brief:
// Returns the message when the config directory cannot be synced.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* cannotSyncConfigDirectory() noexcept;

// Brief:
// Returns the message for an unsafe log file.\n\nParameters:
// - None.
//
// Returns:
// - A static C-string.\n\nErrors:
// - None. Marked noexcept.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
const char* unsafeLogFile() noexcept;

// Parameterized diagnostics: arguments are data, never log fields.

// Brief:
// Wraps a detail string with an "Error: " prefix.\n\nParameters:
// - detail: The error detail text.\n\nReturns:
// - A new string "Error: " + detail.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string exceptionMessage(const std::string& detail);

// Brief;
// Builds a local session failure message.\n\nParameters:
// - detail: The failure detail text.\n\nReturns:
// - A new string "Cannot establish local session: " + detail.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string localSessionFailure(const std::string& detail);

// Brief;
// Builds a logging status failure message.\n\nParameters:
// - detail: The failure detail text.\n\nReturns:
// - A new string "Logging status: " + detail.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string loggingStatusFailure(const std::string& detail);

// Brief;
// Builds a token file open failure message.\n\nParameters:
// - path: The token file path.\n\nReturns:
// - A new string "Failed to open token file: " + path.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string tokenOpenFailed(const std::string& path);

// Brief;
// Builds a token file write failure message.\n\nParameters:
// - path: The token file path.\n\nReturns:
// - A new string "Failed to write token file: " + path.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string tokenWriteFailed(const std::string& path);

// Brief;
// Builds a login process failure message.\n\nParameters:
// - response: The raw sbell response.\n\nReturns:
// - A new string "sbell login process failed:\n" + response.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string loginProcessFailed(const std::string& response);

// Brief;
// Builds a login failure message.\n\nParameters:
// - response: The raw sbell response.\n\nReturns:
// - A new string "Login failed:\n" + response.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string loginFailed(const std::string& response);

// Brief;
// Builds a process start failure message with errno.\n\nParameters:
// - error: The errno value.\n\nReturns:
// - A new string "Cannot start sbell process (errno N)".\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string processStartFailed(int error);

// Brief;
// Builds a process exit failure message with exit code.\n\nParameters:
// - exitCode: The process exit code.\n\nReturns:
// - A new string "sbell process failed (exit N)".\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string processExitFailed(int exitCode);

// Brief;
// Builds an unknown sbell command message.\n\nParameters:
// - name: The unknown command name.\n\nReturns:
// - A new string "Unknown sbell command: " + name.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string unknownSbellCommand(const std::string& name);

// Brief;
// Builds an unknown CLI command message.\n\nParameters:
// - name: The unknown command name.\n\nReturns:
// - A new string "Unknown command: " + name.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string unknownCliCommand(const std::string& name);

// Brief;
// Builds a power action usage message.\n\nParameters:
// - family: The object family ("VM", "Desktop", or "Template").
// - action: The power action name.\n\nReturns:
// - A new string "Usage: pce <family> <action> <number|uuid|name> [--yes]".\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string powerUsage(const std::string& family, const std::string& action);

// Brief;
// Builds a command usage message.\n\nParameters:
// - path: The command path (e.g. "vm status").
// - arguments: The argument string (may be empty).\n\nReturns:
// - A new string "Usage: <path> <arguments>".\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string commandUsage(const std::string& path, const std::string& arguments);

// Brief;
// Builds a row number not found message.\n\nParameters:
// - noun: The object type ("VM" or "Desktop").
// - id: The identifier that failed.
// - count: The number of available items.
// - listCommand: The command to list them.\n\nReturns:
// - A new string explaining the number is out of range and suggesting the list command.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string rowNumberNotFound(const std::string& noun, const std::string& id, std::size_t count,
                              const std::string& listCommand);

// Brief;
// Builds an identifier not found message.\n\nParameters:
// - noun: The object type ("VM" or "Desktop").
// - id: The identifier that failed.
// - listCommand: The command to list them.\n\nReturns:
// - A new string explaining no match was found and suggesting the list command.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string identifierNotFound(const std::string& noun, const std::string& id,
                               const std::string& listCommand);

// Brief;
// Builds a power request failure message.\n\nParameters:
// - action: The power action name.
// - noun: The object type ("VM", "Desktop", or "Template").
// - number: The row number.
// - name: The object name.
// - response: The raw sbell response.\n\nReturns:
// - A new string explaining the action failed for the object, including the raw response.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - None.
std::string powerRequestFailed(const std::string& action, const std::string& noun, int number,
                               const std::string& name, const std::string& response);

// Brief;
// Builds an ambiguous identifier message listing all matching candidates.\n\nParameters:
// - id: The ambiguous identifier.
// - items: The list of candidate records.
// - matches: The indices of matching items.
// - noun: The object type.\n\nReturns:
// - A new string listing each match with its number, name, and UUID.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - Identifiable.
std::string ambiguousIdentifier(const std::string& id, const std::vector<Identifiable>& items,
                                 const std::vector<int>& matches, const std::string& noun);

// Brief:
// Subject classification for unknown input messages.\n\nErrors:
// - None.
//
// Side Effects:
// - None.
//
// Dependencies:
// - None.
enum class Subject { Command, Option, ConfigurationKey, Value };

// Brief;
// Builds an unknown or ambiguous input message with candidate suggestions.\n\nParameters:
// - ambiguous: Whether the input matched multiple candidates.
// - subject: The type of input (command, option, config key, or value).
// - candidates: Up to 5 candidate suggestions.\n\nReturns:
// - A new string describing the unknown/ambiguous input with candidates.\n\nErrors:
// - None.
//
// Side Effects:
// - Allocates and returns a new string.
//
// Dependencies:
// - Subject.
std::string unknownInput(bool ambiguous, Subject subject,
                         const std::vector<std::string>& candidates);
} // namespace Error

// Exception types convey control flow; construction does not print or log.

// Brief:
// Exception thrown when a process is interrupted by a signal.
//
// Parameters:
// - signal: The signal number that interrupted the process.
//
// Returns:
// - Nothing (constructor).
//
// Errors:
// - None.
//
// Side Effects:
// - Stores the signal number and constructs a runtime_error with the interrupted message.
//
// Dependencies:
// - Error::processInterrupted().
class ProcessInterrupted : public std::runtime_error {
  public:
    explicit ProcessInterrupted(int signal);
    const int signalNumber;
};

// Brief;
// Exception thrown when a user cancels an action (e.g. declines confirmation).
//
// Parameters:
// - None.
//
// Returns:
// - Nothing (constructor).
//
// Errors:
// - None.
//
// Side Effects:
// - Constructs a runtime_error with "Action aborted.".
//
// Dependencies:
// - Error::actionCancelled().
class ActionCancelled : public std::runtime_error {
  public:
    ActionCancelled();
};

// Brief;
// Exception for backend-provided diagnostic text. The message is external data,
// not a PCE-owned template.
//
// Parameters:
// - message: The backend error message.
//
// Returns:
// - Nothing (constructor).
//
// Errors:
// - None.
//
// Side Effects:
// - Constructs a runtime_error with the given message.
//
// Dependencies:
// - None.
class BackendFailure : public std::runtime_error {
  public:
    explicit BackendFailure(const std::string& message);
};

// Brief;
// Exception for inventory XML parsing failures.
//
// Parameters:
// - message: The parse error message.
//
// Returns:
// - Nothing (constructor).
//
// Errors:
// - None.
//
// Side Effects:
// - Constructs a BackendFailure with the given message.
//
// Dependencies:
// - BackendFailure.
class InventoryParseError : public BackendFailure {
  public:
    explicit InventoryParseError(const std::string& message);
};

// Brief;
// Exception thrown when no session token is available (not logged in).
//
// Parameters:
// - None.
//
// Returns:
// - Nothing (constructor).
//
// Errors:
// - None.
//
// Side Effects:
// - Constructs a runtime_error with "Not logged in. Please run 'pce login <username>' first.".
//
// Dependencies:
// - Error::notLoggedIn().
class TokenUnavailable : public std::runtime_error {
  public:
    TokenUnavailable();
};

// Brief;
// Exception thrown when the session token has expired.
//
// Parameters:
// - None.
//
// Returns:
// - Nothing (constructor).
//
// Errors:
// - None.
//
// Side Effects:
// - Constructs a runtime_error with "UnAuthorized. Please run 'pce login <username>' first.".
//
// Dependencies:
// - Error::sessionExpired().
class SessionExpired : public std::runtime_error {
  public:
    SessionExpired();
};
} // namespace pvm
