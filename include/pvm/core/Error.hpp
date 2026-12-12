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
void show(std::string_view message);
void show(std::string_view message, std::ostream& output);
void showOnTerminal(std::string_view message);
void showException(const std::exception& error);
void showLoggingUnavailable() noexcept;

// Authentication and sessions
const char* processInterrupted() noexcept;
const char* actionCancelled() noexcept;
const char* notLoggedIn() noexcept;
const char* sessionExpired() noexcept;
const char* homeNotSet() noexcept;
const char* tokenDurabilityFailed() noexcept;
const char* cannotRemoveToken() noexcept;
const char* passwordReadFailed() noexcept;
const char* invalidLoginResponse() noexcept;
const char* loginTokenMissing() noexcept;
const char* loginTokenEmpty() noexcept;
const char* clientTokenEmpty() noexcept;
const char* sessionProbeFailed() noexcept;
const char* sessionValidationFailed() noexcept;
const char* loginRequired() noexcept;
const char* usernameRequired() noexcept;
const char* authenticationRequired() noexcept;
const char* unauthorizedSession() noexcept;

// Input, command validation and completion diagnostics
const char* historyEmpty() noexcept;
const char* inputTooLong() noexcept;
const char* controlCharactersUnsupported() noexcept;
const char* shellOperatorsUnsupported() noexcept;
const char* unclosedInput() noexcept;
const char* argumentLimitExceeded() noexcept;
const char* invalidInputEncoding() noexcept;
const char* commandRequired() noexcept;
const char* incompleteCommand() noexcept;
const char* interactiveCommandRequired() noexcept;
const char* expectedConcurrency() noexcept;
const char* completionNamesNotLoaded() noexcept;
const char* completionSuggestionsLimited() noexcept;
const char* completionReady() noexcept;
const char* completionMoreCandidates() noexcept;
const char* shellAlreadyActive() noexcept;
const char* shellRequiresTerminal() noexcept;
const char* cliUsage() noexcept;
const char* helpHint() noexcept;
const char* globalOptionsUsage() noexcept;
const char* loginUsage() noexcept;
std::string commandSectionRequired(const std::string& section);
const char* noCommandHelp() noexcept;
const char* doUsage() noexcept;
const char* vmUsage() noexcept;
const char* vmStatusUsage() noexcept;
const char* vmInfoUsage() noexcept;
const char* vdiUsage() noexcept;
const char* vdiStatusUsage() noexcept;
const char* vdiTemplatePowerUsage() noexcept;
const char* loggingUsage() noexcept;

// Inventory and target resolution
const char* invalidInventoryXml() noexcept;
const char* invalidInventoryIdentity() noexcept;
const char* unexpectedInventoryObject() noexcept;
const char* inventoryResponseCountMismatch() noexcept;
const char* noVirtualMachines() noexcept;
const char* noVirtualDesktops() noexcept;
const char* noDesktopTemplates() noexcept;
const char* missingIdentifier() noexcept;
const char* invalidClusterResponse() noexcept;

// Process and terminal failures
const char* cannotInstallTerminalHandlers() noexcept;
const char* cannotStartEditor() noexcept;
const char* promptRequiresTerminal() noexcept;
const char* cannotConfigurePrompt() noexcept;
const char* invalidQueryConcurrency() noexcept;
const char* emptyBackendResponse() noexcept;
const char* cannotInstallInterruptHandler() noexcept;
const char* cannotInstallTerminationHandler() noexcept;
const char* cannotInstallHangupHandler() noexcept;
const char* cannotInitializeSpawnActions() noexcept;
const char* cannotInitializeSpawnAttributes() noexcept;
const char* cannotCreateProcessPipe() noexcept;
const char* cannotAllocateProcessDescriptors() noexcept;
const char* cannotConfigureProcessPipe() noexcept;
const char* cannotConfigureSpawn() noexcept;
const char* sbellExecutableMissing() noexcept;
const char* cannotReadProcessOutput() noexcept;
const char* processCommandMissing() noexcept;
const char* cannotPollProcessOutput() noexcept;
const char* invalidProcessOutputDescriptor() noexcept;
const char* cannotWaitForProcess() noexcept;

// Logging and configuration failures
const char* loggingIoUnavailable() noexcept;
const char* loggingUnavailableWarning() noexcept;
const char* invalidLoggingNumber() noexcept;
const char* invalidLoggingLimit() noexcept;
const char* invalidLoggingEnabled() noexcept;
const char* invalidLoggingArchives() noexcept;
const char* unknownLoggingKey() noexcept;
const char* cannotWriteLoggingConfig() noexcept;
const char* untrustedLoggingConfig() noexcept;
const char* invalidLoggingPath() noexcept;
const char* invalidLoggingDirectory() noexcept;
const char* loggingPathTraversal() noexcept;
const char* invalidLoggingLevel() noexcept;
const char* invalidLoggingMaxBytes() noexcept;
const char* absoluteDirectoryRequired() noexcept;
const char* cannotOpenRootDirectory() noexcept;
const char* unsafeDirectoryPath() noexcept;
const char* logDirectoryInaccessible() noexcept;
const char* unsafeLogDirectoryPermissions() noexcept;
const char* logDirectoryNotWritable() noexcept;
const char* cannotRemoveLogProbe() noexcept;
const char* cannotInspectLoggingConfig() noexcept;
const char* cannotReadLoggingConfig() noexcept;
const char* cannotInspectConfigDirectory() noexcept;
const char* loggingConfigTooLarge() noexcept;
const char* invalidLoggingConfigLine() noexcept;
const char* duplicateLoggingKey() noexcept;
const char* loggingConfigRequiresRoot() noexcept;
const char* cannotOpenConfigLock() noexcept;
const char* loggingConfigBusy() noexcept;
const char* cannotCreateLoggingConfig() noexcept;
const char* cannotPersistLoggingConfig() noexcept;
const char* cannotReplaceLoggingConfig() noexcept;
const char* cannotSyncConfigDirectory() noexcept;
const char* unsafeLogFile() noexcept;

// Parameterized diagnostics: arguments are data, never log fields.
std::string exceptionMessage(const std::string& detail);
std::string localSessionFailure(const std::string& detail);
std::string loggingStatusFailure(const std::string& detail);
std::string tokenOpenFailed(const std::string& path);
std::string tokenWriteFailed(const std::string& path);
std::string loginProcessFailed(const std::string& response);
std::string loginFailed(const std::string& response);
std::string processStartFailed(int error);
std::string processExitFailed(int exitCode);
std::string unknownSbellCommand(const std::string& name);
std::string unknownCliCommand(const std::string& name);
std::string powerUsage(const std::string& family, const std::string& action);
std::string commandUsage(const std::string& path, const std::string& arguments);
std::string rowNumberNotFound(const std::string& noun, const std::string& id, std::size_t count,
                              const std::string& listCommand);
std::string identifierNotFound(const std::string& noun, const std::string& id,
                               const std::string& listCommand);
std::string powerRequestFailed(const std::string& action, const std::string& noun, int number,
                               const std::string& name, const std::string& response);
std::string ambiguousIdentifier(const std::string& id, const std::vector<Identifiable>& items,
                                const std::vector<int>& matches, const std::string& noun);
enum class Subject { Command, Option, ConfigurationKey, Value };
std::string unknownInput(bool ambiguous, Subject subject,
                         const std::vector<std::string>& candidates);
} // namespace Error

// Exception types convey control flow; construction does not print or log.
class ProcessInterrupted : public std::runtime_error {
  public:
    explicit ProcessInterrupted(int signal);
    const int signalNumber;
};
class ActionCancelled : public std::runtime_error {
  public:
    ActionCancelled();
};
// Backend-provided diagnostic text is external data, not a PCE-owned template.
class BackendFailure : public std::runtime_error {
  public:
    explicit BackendFailure(const std::string& message);
};
class InventoryParseError : public BackendFailure {
  public:
    explicit InventoryParseError(const std::string& message);
};
class TokenUnavailable : public std::runtime_error {
  public:
    TokenUnavailable();
};
class SessionExpired : public std::runtime_error {
  public:
    SessionExpired();
};
} // namespace pvm
