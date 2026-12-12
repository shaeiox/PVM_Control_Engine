#pragma once
#include <pvm/logging/LogConfig.hpp>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace pvm {
enum class LogLevel { Debug, Info, Warn, Error };

// Brief:
// Holds a single structured log field value (string, int64, double, or bool).
struct LogValue {
    std::variant<std::string, std::int64_t, double, bool> data;
    LogValue(const char* v) : data(std::string(v)) {}
    LogValue(std::string v) : data(std::move(v)) {}
    LogValue(int v) : data(std::int64_t(v)) {}
    LogValue(std::size_t v) : data(std::int64_t(v)) {}
    LogValue(double v) : data(v) {}
    LogValue(bool v) : data(v) {}
};

// Brief:
// A list of named log fields.
using LogFields = std::vector<std::pair<std::string, LogValue>>;

// Synchronous, single-threaded CLI logger; process concurrency uses flock.
// Payloads, argv, tokens, names and exception text must NEVER be passed here.
class Logger {
public:
    // Brief:
    // Returns the singleton Logger instance.
    //
    // Algorithm:
    // 1. Returns a static local Logger object.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A reference to the singleton Logger.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static Logger& instance();

    // Brief:
    // Initializes the logger with a config and optional session id.
    //
    // Algorithm:
    // 1. Closes any existing logger state.
    // 2. Resets warning and pruning flags, span counters.
    // 3. Copies and validates the config.
    // 4. If logging is disabled, returns.
    // 5. Generates a run id and stores the session id.
    // 6. Opens the log directory and lock file.
    // 7. Validates directory ownership and permissions.
    // 8. Marks the logger as active.
    // 9. On any exception, closes and shows a logging-unavailable warning.
    //
    // Parameters:
    // - config: The LogConfig to use.
    // - sessionId: An optional session identifier string.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Never throws; failures result in a non-active logger with a warning.
    //
    // Side Effects:
    // - Opens log directory and lock file on disk.
    // - May write a logging-unavailable warning to stderr.
    //
    // Dependencies:
    // - LogConfig::validate(), openLogDirectory(), openManaged(), makeId(),
    //   Error::loggingIoUnavailable(), Error::showLoggingUnavailable().
    void initialize(const LogConfig& config, const std::string& sessionId = "") noexcept;

    // Brief:
    // Generates a unique session/run id.
    //
    // Algorithm:
    // 1. Tries to read 16 random bytes from getrandom().
    // 2. On success, formats them as a hex string.
    // 3. On failure, falls back to pid and steady_clock timestamp.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A unique id string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Reads from the kernel's random number source.
    //
    // Dependencies:
    // - getrandom(), getpid(), std::chrono::steady_clock.
    static std::string makeId();

    // Brief:
    // Closes the logger and releases all file descriptors.
    //
    // Algorithm:
    // 1. Closes file_, lock_, and directory_ if open.
    // 2. Marks the logger as inactive.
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
    // - Closes file descriptors.
    //
    // Dependencies:
    // - None.
    void close() noexcept;

    // Brief:
    // Checks whether logging is enabled for the given level.
    //
    // Algorithm:
    // 1. Returns false if the logger is not active.
    // 2. For Debug level, returns false unless config level is "debug".
    // 3. Returns true otherwise.
    //
    // Parameters:
    // - level: The LogLevel to check (default Info).
    //
    // Returns:
    // - true when logging is enabled for the given level.
    //
    // Errors:
    // - None. Marked noexcept.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    bool enabled(LogLevel level = LogLevel::Info) const noexcept;

    // Brief:
    // Writes a structured log event.
    //
    // Algorithm:
    // 1. Returns if logging is not enabled for the level.
    // 2. Builds a JSON record with timestamp, level, event, run_id, pid, uid, euid,
    //    span ids, session id, and fields.
    // 3. Truncates fields if the record would exceed maxRecord.
    // 4. Appends the record to the log file.
    // 5. On any exception, closes and shows a warning.
    //
    // Parameters:
    // - level: The LogLevel of the event.
    // - event: The event name (truncated to 96 chars).
    // - fields: Additional named fields (names truncated to 64 chars).
    // - span: The span id (defaults to currentSpan).
    // - parent: The parent span id.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Never throws; failures close the logger and show a warning.
    //
    // Side Effects:
    // - Writes a JSON record to the log file.
    // - May take a file lock (bounded 50ms wait).
    // - May rotate or prune log files.
    //
    // Dependencies:
    // - timestamp(), label(), json(), valueJson(), append(), openManaged().
    void event(LogLevel level, const std::string& event,
               const LogFields& fields = {}, std::uint64_t span = 0,
               std::uint64_t parent = 0) noexcept;

    // Brief:
    // Logs a one-time "logging unavailable" warning.
    //
    // Algorithm:
    // 1. If not already warned, sets warned_ and shows the warning via Error::showLoggingUnavailable().
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing. Marked noexcept.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Writes a warning to stderr (once).
    //
    // Dependencies:
    // - Error::showLoggingUnavailable().
    void warning() noexcept;

    // Current span id for the synchronous context.
    std::uint64_t currentSpan = 0;
    // Next span id to assign.
    std::uint64_t nextSpan = 0;

    // Brief:
    // Returns the LogConfig being used.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the LogConfig.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    const LogConfig& config() const { return config_; }

    // Brief:
    // Destructs the logger, closing any open file descriptors.
    //
    // Algorithm:
    // 1. Calls close().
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
    // - Closes file descriptors.
    //
    // Dependencies:
    // - close().
    ~Logger();

private:
    LogConfig config_;
    bool active_ = false, warned_ = false, pruned_ = false;
    int directory_ = -1, lock_ = -1, file_ = -1;
    std::string runId_, sessionId_;
    void append(const std::string& record);
};

// Records start/end even on exceptions, without copying sensitive exception text.
class LogSpan {
public:
    // Brief:
    // Constructs a LogSpan and logs a "started" event.
    //
    // Algorithm:
    // 1. Assigns a new span id (incrementing nextSpan).
    // 2. Sets parent to explicitParent or the currentSpan.
    // 3. Records the current uncaught exception count.
    // 4. Checks if logging is enabled for the level.
    // 5. If active and not detached, updates currentSpan to this id.
    // 6. Logs a "<name>.started" event.
    //
    // Parameters:
    // - name: The span name (used in event names like "<name>.started").
    // - level: The LogLevel (default Debug).
    // - fields: Additional log fields.
    // - explicitParent: An optional explicit parent span id (detaches from synchronous context if set).
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs a "<name>.started" event when active.
    //
    // Dependencies:
    // - Logger::instance(), Logger::event(), std::uncaught_exceptions().
    explicit LogSpan(std::string name, LogLevel level = LogLevel::Debug,
                     LogFields fields = {},
                     std::optional<std::uint64_t> explicitParent = std::nullopt);
    // Brief:
    // Returns the context id: this span's id when active, otherwise the parent.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - The context id. Marked noexcept.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    std::uint64_t contextId() const noexcept { return active_ ? id_ : parent_; }
    // Brief:
    // Destructs the LogSpan, logging a "finished" event if not already finished.
    //
    // Algorithm:
    // 1. If not finished, calls finish() with "failed" when an exception is currently
    //    being handled that wasn't present at construction, otherwise "success".
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing. Marked noexcept.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs a "<name>.finished" event when active.
    //
    // Dependencies:
    // - finish(), std::uncaught_exceptions().
    ~LogSpan() noexcept;
    // Brief:
    // Finishes the span and logs a "finished" event.
    //
    // Algorithm:
    // 1. Returns if already finished or not active.
    // 2. Marks finished.
    // 3. Computes duration in milliseconds.
    // 4. Logs a "<name>.finished" event with outcome and duration_ms fields.
    // 5. If not detached, restores currentSpan to parent.
    // 6. On any exception, shows a warning.
    //
    // Parameters:
    // - outcome: The outcome string (e.g. "success", "failed", "cancelled").
    // - fields: Additional log fields.
    //
    // Returns:
    // - Nothing. Marked noexcept.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs a "<name>.finished" event when active.
    //
    // Dependencies:
    // - Logger::instance(), Logger::event(), std::chrono::steady_clock.
    void finish(const std::string& outcome = "success", LogFields fields = {}) noexcept;
    LogSpan(const LogSpan&) = delete;
    LogSpan& operator=(const LogSpan&) = delete;

private:
    std::string name_;
    LogLevel level_;
    std::uint64_t id_, parent_;
    int exceptions_;
    bool finished_ = false, active_, detached_;
    std::chrono::steady_clock::time_point start_;
};
}
