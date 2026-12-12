#include <pvm/core/Error.hpp>
#include <algorithm>
#include <iostream>
#include <unistd.h>

namespace pvm {
namespace Error {
void show(std::string_view message, std::ostream& output) {
    output << message << '\n';
}
void show(std::string_view message) {
    show(message, std::cerr);
}
void showOnTerminal(std::string_view message) {
    // The line editor is in raw mode: newlines need an explicit carriage return.
    for (char c : message) {
        if (c == '\n')
            std::cout << '\r';
        std::cout << c;
    }
    std::cout << "\r\n";
}
void showException(const std::exception& error) {
    show(exceptionMessage(error.what()));
}
// Fail-open logging must not allocate, recurse into Logger, or throw.
void showLoggingUnavailable() noexcept {
    const std::string_view message(loggingUnavailableWarning());
    (void)::write(STDERR_FILENO, message.data(), message.size());
}

// Authentication and sessions
const char* processInterrupted() noexcept {
    return "Interrupted while waiting for sbell; operation outcome may be unknown.";
}
const char* actionCancelled() noexcept {
    return "Action aborted.";
}
const char* notLoggedIn() noexcept {
    return "Not logged in. Please run 'pce login <username>' first.";
}
const char* sessionExpired() noexcept {
    return "UnAuthorized. Please run 'pce login <username>' first.";
}
const char* homeNotSet() noexcept {
    return "HOME is not set; cannot locate the token file";
}
const char* tokenDurabilityFailed() noexcept {
    return "Token replaced, but directory sync failed; persistence after a crash is uncertain.";
}
const char* cannotRemoveToken() noexcept {
    return "Cannot remove local token";
}
const char* passwordReadFailed() noexcept {
    return "Failed to read password";
}
const char* invalidLoginResponse() noexcept {
    return "Invalid login response";
}
const char* loginTokenMissing() noexcept {
    return "Token not found";
}
const char* loginTokenEmpty() noexcept {
    return "Empty token";
}
const char* clientTokenEmpty() noexcept {
    return "Token is empty";
}
const char* sessionProbeFailed() noexcept {
    return "Unable to validate session with whoami.";
}
const char* sessionValidationFailed() noexcept {
    return "Session validation failed; token retained. Retry the shell later.";
}
const char* loginRequired() noexcept {
    return "Login required. Ctrl-C or Ctrl-D cancels and exits the shell.";
}
const char* usernameRequired() noexcept {
    return "Enter a non-empty username without control characters.";
}
const char* authenticationRequired() noexcept {
    return "Authentication required.";
}
const char* unauthorizedSession() noexcept {
    return "Session expired or unauthorized.";
}

// Input, command validation and completion diagnostics
const char* historyEmpty() noexcept {
    return "History is empty.";
}
const char* inputTooLong() noexcept {
    return "Input exceeds 4096 bytes; nothing executed.";
}
const char* controlCharactersUnsupported() noexcept {
    return "Control characters and multiline input are not supported.";
}
const char* shellOperatorsUnsupported() noexcept {
    return "Shell operators are not supported. Quote literal names containing special characters.";
}
const char* unclosedInput() noexcept {
    return "Unclosed quote or trailing escape; nothing executed.";
}
const char* argumentLimitExceeded() noexcept {
    return "Too many arguments (maximum 64).";
}
const char* invalidInputEncoding() noexcept {
    return "Invalid UTF-8 or control characters in input.";
}
const char* commandRequired() noexcept {
    return "A command is required after global options.";
}
const char* incompleteCommand() noexcept {
    return "Incomplete command. Use help for the available subcommands.";
}
const char* interactiveCommandRequired() noexcept {
    return "This command requires the interactive shell.";
}
const char* expectedConcurrency() noexcept {
    return "Expected concurrency value: 1..6.";
}
const char* completionNamesNotLoaded() noexcept {
    return "Names are not loaded. Run list or refresh in the target section.";
}
const char* completionSuggestionsLimited() noexcept {
    return "Suggestions are limited; type a longer prefix or UUID.";
}
const char* completionReady() noexcept {
    return "Command complete. Press Enter to execute.";
}
const char* completionMoreCandidates() noexcept {
    return "More candidates exist; type a longer prefix.";
}
const char* shellAlreadyActive() noexcept {
    return "A shell is already active, or no interactive terminal is available.";
}
const char* shellRequiresTerminal() noexcept {
    return "Interactive shell requires terminal input and output. Use pce <command> for scripts.";
}
const char* cliUsage() noexcept {
    return "Usage: pce <command> [arguments]";
}
const char* helpHint() noexcept {
    return "Run 'pce help' for more information.";
}
const char* globalOptionsUsage() noexcept {
    return "Usage: pce [--query-concurrency <1..6>] [--debug|--no-log] <command> [arguments]";
}
const char* loginUsage() noexcept {
    return "Usage: pce login <username>";
}
std::string commandSectionRequired(const std::string& section) {
    return "This command is available in the " + section +
           " section. Use: enter " + section + ". Nothing executed.";
}
const char* noCommandHelp() noexcept {
    return "No matching command help. Use commands to list all categories.";
}
const char* doUsage() noexcept {
    return "Usage: do <public-command>";
}
const char* vmUsage() noexcept {
    return "Usage: pce vm <status|info|start|stop|pause|resume|reset|kill> [id] [--yes]\n       "
           "pce vm <number|uuid|name>";
}
const char* vmStatusUsage() noexcept {
    return "Usage: pce vm status";
}
const char* vmInfoUsage() noexcept {
    return "Usage: pce vm info <number|uuid|name>";
}
const char* vdiUsage() noexcept {
    return "Usage: pce vdi <status|template|start|stop|pause|resume|reset|kill> [id] [--yes]\n     "
           "  pce vdi <number|uuid|name>";
}
const char* vdiStatusUsage() noexcept {
    return "Usage: pce vdi status <number|uuid|name>";
}
const char* vdiTemplatePowerUsage() noexcept {
    return "Usage: pce vdi template <start|stop|pause|resume|reset|kill> <number|uuid|name> "
           "[--yes]";
}
const char* loggingUsage() noexcept {
    return "Usage: pce logs <status|enable|disable> | logs level <info|debug>\n       pce config show\n       pce config set "
           "logging.<enabled|directory|level|max_bytes|archives> <value>";
}

// Inventory and target resolution
const char* invalidInventoryXml() noexcept {
    return "Malformed or unsupported inventory XML; no records published.";
}
const char* invalidInventoryIdentity() noexcept {
    return "Inventory object has a missing or invalid UUID/name; no records published.";
}
const char* unexpectedInventoryObject() noexcept {
    return "Unexpected inventory object schema; no records published.";
}
const char* inventoryResponseCountMismatch() noexcept {
    return "Inventory response count does not match the requested families.";
}
const char* noVirtualMachines() noexcept {
    return "No virtual machines found.";
}
const char* noVirtualDesktops() noexcept {
    return "No virtual desktops found.";
}
const char* noDesktopTemplates() noexcept {
    return "No desktop templates found.";
}
const char* missingIdentifier() noexcept {
    return "Missing identifier.";
}
const char* invalidClusterResponse() noexcept {
    return "Invalid sbell response: <sball-config> not found";
}

// Process and terminal failures
const char* cannotInstallTerminalHandlers() noexcept {
    return "Cannot install terminal signal handlers";
}
const char* cannotStartEditor() noexcept {
    return "Cannot start terminal editor";
}
const char* promptRequiresTerminal() noexcept {
    return "No terminal for interactive prompt";
}
const char* cannotConfigurePrompt() noexcept {
    return "Cannot configure prompt";
}
const char* invalidQueryConcurrency() noexcept {
    return "Query concurrency must be between 1 and 6";
}
const char* emptyBackendResponse() noexcept {
    return "Empty sbell response";
}
const char* cannotInstallInterruptHandler() noexcept {
    return "Cannot install process interrupt handler";
}
const char* cannotInstallTerminationHandler() noexcept {
    return "Cannot install process termination handler";
}
const char* cannotInstallHangupHandler() noexcept {
    return "Cannot install process hangup handler";
}
const char* cannotInitializeSpawnActions() noexcept {
    return "Cannot initialize spawn actions";
}
const char* cannotInitializeSpawnAttributes() noexcept {
    return "Cannot initialize spawn attributes";
}
const char* cannotCreateProcessPipe() noexcept {
    return "Failed to create process pipe";
}
const char* cannotAllocateProcessDescriptors() noexcept {
    return "Cannot allocate process descriptors";
}
const char* cannotConfigureProcessPipe() noexcept {
    return "Cannot configure process pipe";
}
const char* cannotConfigureSpawn() noexcept {
    return "Cannot configure process spawn";
}
const char* sbellExecutableMissing() noexcept {
    return "'sbell' executable not found in PATH";
}
const char* cannotReadProcessOutput() noexcept {
    return "Failed to read sbell output";
}
const char* processCommandMissing() noexcept {
    return "No command provided";
}
const char* cannotPollProcessOutput() noexcept {
    return "Failed to poll sbell output";
}
const char* invalidProcessOutputDescriptor() noexcept {
    return "Invalid sbell output descriptor";
}
const char* cannotWaitForProcess() noexcept {
    return "Failed to wait for sbell process";
}

// Logging and configuration failures
const char* loggingIoUnavailable() noexcept {
    return "Logging I/O unavailable";
}
const char* loggingUnavailableWarning() noexcept {
    return "Warning: PCE logging unavailable; continuing without logs. Run 'pce logs status'.\n";
}
const char* invalidLoggingNumber() noexcept {
    return "Logging limit must be a positive decimal integer (archives may be zero)";
}
const char* invalidLoggingLimit() noexcept {
    return "Invalid logging limit";
}
const char* invalidLoggingEnabled() noexcept {
    return "logging.enabled must be true or false";
}
const char* invalidLoggingArchives() noexcept {
    return "logging.archives must be between 0 and 20";
}
const char* unknownLoggingKey() noexcept {
    return "Unknown logging configuration key";
}
const char* cannotWriteLoggingConfig() noexcept {
    return "Cannot write logging configuration";
}
const char* untrustedLoggingConfig() noexcept {
    return "Logging configuration must be owner-controlled and not group/world writable";
}
const char* invalidLoggingPath() noexcept {
    return "Logging directory must be an absolute, non-root path without control characters";
}
const char* invalidLoggingDirectory() noexcept {
    return "Invalid logging directory";
}
const char* loggingPathTraversal() noexcept {
    return "Logging directory cannot contain . or .. components";
}
const char* invalidLoggingLevel() noexcept {
    return "logging.level must be info or debug";
}
const char* invalidLoggingMaxBytes() noexcept {
    return "logging.max_bytes must be between 16384 and 1073741824";
}
const char* absoluteDirectoryRequired() noexcept {
    return "Expected absolute directory path";
}
const char* cannotOpenRootDirectory() noexcept {
    return "Cannot open root directory";
}
const char* unsafeDirectoryPath() noexcept {
    return "Unsafe directory path";
}
const char* logDirectoryInaccessible() noexcept {
    return "Directory is missing, inaccessible or contains a symlink";
}
const char* unsafeLogDirectoryPermissions() noexcept {
    return "Log directory must not grant access to other users; use mode 2770";
}
const char* logDirectoryNotWritable() noexcept {
    return "Log directory is not writable";
}
const char* cannotRemoveLogProbe() noexcept {
    return "Cannot remove log directory probe";
}
const char* cannotInspectLoggingConfig() noexcept {
    return "Cannot inspect logging configuration";
}
const char* cannotReadLoggingConfig() noexcept {
    return "Cannot read logging configuration";
}
const char* cannotInspectConfigDirectory() noexcept {
    return "Cannot inspect configuration directory";
}
const char* loggingConfigTooLarge() noexcept {
    return "Logging configuration is too large";
}
const char* invalidLoggingConfigLine() noexcept {
    return "Invalid logging configuration line";
}
const char* duplicateLoggingKey() noexcept {
    return "Duplicate logging configuration key";
}
const char* loggingConfigRequiresRoot() noexcept {
    return "Changing system logging settings requires root";
}
const char* cannotOpenConfigLock() noexcept {
    return "Cannot open configuration lock";
}
const char* loggingConfigBusy() noexcept {
    return "Logging configuration is being changed; retry";
}
const char* cannotCreateLoggingConfig() noexcept {
    return "Cannot create temporary logging configuration";
}
const char* cannotPersistLoggingConfig() noexcept {
    return "Cannot persist logging configuration";
}
const char* cannotReplaceLoggingConfig() noexcept {
    return "Cannot replace logging configuration";
}
const char* cannotSyncConfigDirectory() noexcept {
    return "Cannot sync configuration directory";
}
const char* unsafeLogFile() noexcept {
    return "Unsafe log file (symlink or hard link)";
}

std::string exceptionMessage(const std::string& detail) {
    return "Error: " + detail;
}

std::string localSessionFailure(const std::string& detail) {
    return "Cannot establish local session: " + detail;
}

std::string loggingStatusFailure(const std::string& detail) {
    return "Logging status: " + detail;
}

std::string tokenOpenFailed(const std::string& path) {
    return "Failed to open token file: " + path;
}

std::string tokenWriteFailed(const std::string& path) {
    return "Failed to write token file: " + path;
}

std::string loginProcessFailed(const std::string& response) {
    return "sbell login process failed:\n" + response;
}

std::string loginFailed(const std::string& response) {
    return "Login failed:\n" + response;
}

std::string processStartFailed(int error) {
    return "Cannot start sbell process (errno " + std::to_string(error) + ")";
}

std::string processExitFailed(int exitCode) {
    return "sbell process failed (exit " + std::to_string(exitCode) + ")";
}

std::string unknownSbellCommand(const std::string& name) {
    return "Unknown sbell command: " + name;
}

std::string unknownCliCommand(const std::string& name) {
    return "Unknown command: " + name;
}

std::string powerUsage(const std::string& family, const std::string& action) {
    return "Usage: pce " + family + " " + action + " <number|uuid|name> [--yes]";
}

std::string commandUsage(const std::string& path, const std::string& arguments) {
    return "Usage: " + path + (arguments.empty() ? "" : " " + arguments);
}

std::string rowNumberNotFound(const std::string& noun, const std::string& id, std::size_t count,
                              const std::string& listCommand) {
    return "No " + noun + " with number " + id + " (available: 1.." + std::to_string(count) + ")." +
           " Run 'pce " + listCommand + "' to list them.";
}

std::string identifierNotFound(const std::string& noun, const std::string& id,
                               const std::string& listCommand) {
    return "No " + noun + " matches '" + id + "'." + " Run 'pce " + listCommand + "' to list them.";
}

std::string powerRequestFailed(const std::string& action, const std::string& noun, int number,
                               const std::string& name, const std::string& response) {
    return "sbell '" + action + "' failed for " + noun + " #" + std::to_string(number) + " '" +
           name + "':\n" + response;
}

std::string ambiguousIdentifier(const std::string& id, const std::vector<Identifiable>& items,
                                const std::vector<int>& matches, const std::string& noun) {
    std::string message = "Ambiguous identifier '" + id + "' matches " +
                          std::to_string(matches.size()) + " " + noun + "s:";

    for (int index : matches) {
        message += "\n  #" + std::to_string(items[index].number) + "  " + items[index].name +
                   "  (" + items[index].uuid + ")";
    }

    message += "\nUse the row number or the full UUID.";

    return message;
}

std::string unknownInput(bool ambiguous, Subject subject,
                         const std::vector<std::string>& candidates) {
    std::string result = ambiguous ? "Ambiguous " : "Unknown ";
    switch (subject) {
    case Subject::Command:
        result += "command";
        break;
    case Subject::Option:
        result += "option";
        break;
    case Subject::ConfigurationKey:
        result += "configuration key";
        break;
    case Subject::Value:
        result += "value";
        break;
    }
    result += ".";
    if (!candidates.empty()) {
        result += " Candidates:";
        for (std::size_t i = 0; i < std::min<std::size_t>(candidates.size(), 5); ++i)
            result += " " + candidates[i];
        result += ".";
    }
    return result + " Nothing executed; use the full command or Tab.";
}
} // namespace Error
ProcessInterrupted::ProcessInterrupted(int signal)
    : std::runtime_error(Error::processInterrupted()), signalNumber(signal) {}
ActionCancelled::ActionCancelled() : std::runtime_error(Error::actionCancelled()) {}
BackendFailure::BackendFailure(const std::string& message) : std::runtime_error(message) {}
InventoryParseError::InventoryParseError(const std::string& message) : BackendFailure(message) {}
TokenUnavailable::TokenUnavailable() : std::runtime_error(Error::notLoggedIn()) {}
SessionExpired::SessionExpired() : std::runtime_error(Error::sessionExpired()) {}
} // namespace pvm
