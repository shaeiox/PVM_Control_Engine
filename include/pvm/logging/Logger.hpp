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
struct LogValue {
    std::variant<std::string, std::int64_t, double, bool> data;
    LogValue(const char* v) : data(std::string(v)) {}
    LogValue(std::string v) : data(std::move(v)) {}
    LogValue(int v) : data(std::int64_t(v)) {}
    LogValue(std::size_t v) : data(std::int64_t(v)) {}
    LogValue(double v) : data(v) {}
    LogValue(bool v) : data(v) {}
};
using LogFields = std::vector<std::pair<std::string, LogValue>>;

// Synchronous, single-threaded CLI logger; process concurrency uses flock.
// Payloads, argv, tokens, names and exception text must NEVER be passed here.
class Logger {
public:
    static Logger& instance();
    void initialize(const LogConfig& config, const std::string& sessionId = "") noexcept;
    static std::string makeId();
    void close() noexcept;
    bool enabled(LogLevel level = LogLevel::Info) const noexcept;
    void event(LogLevel level, const std::string& event,
               const LogFields& fields = {}, std::uint64_t span = 0,
               std::uint64_t parent = 0) noexcept;
    void warning() noexcept;
    std::uint64_t currentSpan = 0;
    std::uint64_t nextSpan = 0;
    const LogConfig& config() const { return config_; }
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
    explicit LogSpan(std::string name, LogLevel level = LogLevel::Debug,
                     LogFields fields = {},
                     std::optional<std::uint64_t> explicitParent = std::nullopt);
    // An explicit parent creates a detached span: concurrent operations may
    // finish out of order without modifying the synchronous context stack.
    std::uint64_t contextId() const noexcept { return active_ ? id_ : parent_; }
    ~LogSpan() noexcept;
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
