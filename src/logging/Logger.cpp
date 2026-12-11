#include <pvm/logging/Logger.hpp>
#include <pvm/cli/VersionCommand.hpp>
#include <cerrno>
#include <ctime>
#include <exception>
#include <fcntl.h>
#include <iomanip>
#include <locale>
#include <pwd.h>
#include <sstream>
#include <stdexcept>
#include <sys/file.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

namespace pvm {
namespace {
constexpr std::size_t maxRecord = 8192;
const char* label(LogLevel l) {
    switch (l) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info: return "INFO";
        case LogLevel::Warn: return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "ERROR";
}
std::string json(const std::string& value, std::size_t limit = 512) {
    // ASCII escaping also makes arbitrary byte sequences valid single-line JSON.
    // Operational identifiers are ASCII; no raw names/payloads are logged.
    std::string out = "\"";
    static const char* hex = "0123456789abcdef";
    auto n = std::min(value.size(), limit);
    for (std::size_t i = 0; i < n; ++i) {
        unsigned char c = value[i];
        if (c == '"' || c == '\\') { out += '\\'; out += char(c); }
        else if (c < 32 || c >= 127) {
            out += "\\u00"; out += hex[c >> 4]; out += hex[c & 15];
        } else out += char(c);
    }
    if (value.size() > n) out += "...[truncated]";
    return out + '"';
}
std::string timestamp() {
    auto now = std::chrono::system_clock::now();
    auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
    ::gmtime_r(&t, &utc);
    char date[32];
    ::strftime(date, sizeof(date), "%Y-%m-%dT%H:%M:%S", &utc);
    std::ostringstream s;
    s << date << '.' << std::setfill('0') << std::setw(3) << millis.count() % 1000 << 'Z';
    return s.str();
}
std::string valueJson(const LogValue& v) {
    if (auto p = std::get_if<std::string>(&v.data)) return json(*p);
    if (auto p = std::get_if<std::int64_t>(&v.data)) return std::to_string(*p);
    if (auto p = std::get_if<bool>(&v.data)) return *p ? "true" : "false";
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::fixed << std::setprecision(3) << std::get<double>(v.data);
    return s.str();
}
[[noreturn]] void ioError() { throw std::runtime_error("Logging I/O unavailable"); }
int openManaged(int dir, const char* name) {
    int fd = ::openat(dir, name, O_RDWR | O_APPEND | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, 0660);
    if (fd < 0) ioError();
    struct stat s{}, d{};
    if (::fstat(fd, &s) || ::fstat(dir, &d) || !S_ISREG(s.st_mode) || s.st_nlink != 1
        || s.st_gid != d.st_gid) {
        ::close(fd); ioError();
    }
    if ((s.st_mode & 0777) != 0660) {
        if ((s.st_uid != ::geteuid() && ::geteuid() != 0) || ::fchmod(fd, 0660)) { ::close(fd); ioError(); }
    }
    return fd;
}
struct Unlock {
    int fd;
    ~Unlock() { ::flock(fd, LOCK_UN); }
};
bool statName(int dir, const std::string& name, struct stat& s) {
    if (::fstatat(dir, name.c_str(), &s, AT_SYMLINK_NOFOLLOW) == 0) {
        if (!S_ISREG(s.st_mode) || s.st_nlink != 1) ioError();
        return true;
    }
    if (errno != ENOENT) ioError();
    return false;
}
void removeName(int dir, const std::string& name) {
    if (::unlinkat(dir, name.c_str(), 0) && errno != ENOENT) ioError();
}
}
Logger& Logger::instance() { static Logger logger; return logger; }
Logger::~Logger() { close(); }
void Logger::close() noexcept {
    for (int* fd : {&file_, &lock_, &directory_}) {
        if (*fd >= 0) ::close(*fd);
        *fd = -1;
    }
    active_ = false;
}
void Logger::warning() noexcept {
    if (!warned_) {
        warned_ = true;
        const char message[] = "Warning: PCE logging unavailable; continuing without logs. Run 'pce logs status'.\n";
        // A single bounded best-effort diagnostic, never stdout or a payload.
        (void)::write(STDERR_FILENO, message, sizeof(message) - 1);
    }
}
std::string Logger::makeId() {
    unsigned char random[16];
    if (::getrandom(random, sizeof(random), GRND_NONBLOCK) != sizeof(random))
        return std::to_string(::getpid()) + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::ostringstream id;
    for (auto c : random) id << std::hex << std::setfill('0') << std::setw(2) << int(c);
    return id.str();
}
void Logger::initialize(const LogConfig& config, const std::string& sessionId) noexcept {
    close();
    warned_ = false;
    pruned_ = false;
    currentSpan = nextSpan = 0;
    try {
        config_ = config;
        config_.validate();
        if (!config_.enabled) return;
        runId_ = makeId();
        sessionId_ = sessionId;
        directory_ = openLogDirectory(config_.directory);
        struct stat s{};
        if (::fstat(directory_, &s) || (s.st_mode & 0007)
            || (s.st_uid != 0 && s.st_uid != ::geteuid())) ioError();
        lock_ = openManaged(directory_, ".pce.lock");
        active_ = true;
    } catch (...) { close(); warning(); }
}
bool Logger::enabled(LogLevel level) const noexcept {
    return active_ && (level != LogLevel::Debug || config_.level == "debug");
}
void Logger::event(LogLevel level, const std::string& eventName,
                   const LogFields& fields, std::uint64_t span, std::uint64_t parent) noexcept {
    if (!enabled(level)) return;
    try {
        std::string out = "{\"timestamp\":" + json(timestamp()) + ",\"level\":" + json(label(level))
            + ",\"event\":" + json(eventName, 96) + ",\"run_id\":" + json(runId_)
            + ",\"pid\":" + std::to_string(::getpid())
            + ",\"uid\":" + std::to_string(::getuid())
            + ",\"euid\":" + std::to_string(::geteuid())
            + ",\"span_id\":" + std::to_string(span ? span : currentSpan)
            + ",\"parent_span_id\":" + std::to_string(parent);
        if (!sessionId_.empty()) out += ",\"session_id\":" + json(sessionId_);
        bool truncated = false;
        for (const auto& field : fields) {
            std::string next = ',' + json(field.first, 64) + ':' + valueJson(field.second);
            if (out.size() + next.size() + 40 > maxRecord) { truncated = true; break; }
            out += next;
        }
        if (truncated) out += ",\"record_truncated\":true";
        out += "}\n";
        append(out);
    } catch (...) { close(); warning(); }
}
void Logger::append(const std::string& record) {
    // Bounded lock wait: diagnostics must not hang VM operations. No lock is
    // held while waiting for sbell, parsing, or prompting the user.
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(50);
    while (::flock(lock_, LOCK_EX | LOCK_NB)) {
        if ((errno != EWOULDBLOCK && errno != EINTR)
            || std::chrono::steady_clock::now() >= deadline) ioError();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    Unlock unlock{lock_};
    // All processes retain the same lock inode. Never rotate/unlink .pce.lock.
    // Prune archives after limits shrink, including oversized older archives.
    if (!pruned_) {
        for (unsigned i = 1; i <= 20; ++i) {
            std::string name = "pce.log." + std::to_string(i);
            struct stat s{};
            if (statName(directory_, name, s)
                && (i > config_.archives || std::uint64_t(s.st_size) > config_.maxBytes))
                removeName(directory_, name);
        }
        pruned_ = true;
    }
    struct stat named{}, opened{};
    bool exists = statName(directory_, "pce.log", named);
    if (file_ >= 0 && (::fstat(file_, &opened) || !exists
        || named.st_ino != opened.st_ino || named.st_dev != opened.st_dev)) {
        ::close(file_); file_ = -1;
    }
    if (file_ < 0) file_ = openManaged(directory_, "pce.log");
    if (::fstat(file_, &opened)) ioError();
    if (std::uint64_t(opened.st_size) + record.size() > config_.maxBytes) {
        ::close(file_); file_ = -1;
        if (config_.archives == 0 || std::uint64_t(opened.st_size) > config_.maxBytes) {
            removeName(directory_, "pce.log");
        } else {
            removeName(directory_, "pce.log." + std::to_string(config_.archives));
            for (unsigned i = config_.archives; i > 1; --i) {
                std::string from = "pce.log." + std::to_string(i - 1);
                std::string to = "pce.log." + std::to_string(i);
                if (::renameat(directory_, from.c_str(), directory_, to.c_str()) && errno != ENOENT) ioError();
            }
            if (::renameat(directory_, "pce.log", directory_, "pce.log.1")) ioError();
        }
        file_ = openManaged(directory_, "pce.log");
    }
    // Recover a partial final line left by a killed writer / ENOSPC.
    struct stat s{};
    if (::fstat(file_, &s)) ioError();
    if (s.st_size > 0) {
        char last;
        if (::pread(file_, &last, 1, s.st_size - 1) != 1) ioError();
        if (last != '\n') {
            char tail[maxRecord];
            auto count = std::min<std::size_t>(maxRecord, s.st_size);
            if (::pread(file_, tail, count, s.st_size - count) != static_cast<ssize_t>(count)) ioError();
            std::size_t end = count;
            while (end > 0 && tail[end - 1] != '\n') --end;
            if (::ftruncate(file_, s.st_size - count + end)) ioError();
        }
    }
    std::size_t offset = 0;
    while (offset < record.size()) {
        ssize_t n = ::write(file_, record.data() + offset, record.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) ioError();
        offset += static_cast<std::size_t>(n);
    }
}
LogSpan::LogSpan(std::string name, LogLevel level, LogFields fields,
                 std::optional<std::uint64_t> explicitParent)
    : name_(std::move(name)), level_(level),
      id_(++Logger::instance().nextSpan), parent_(explicitParent.value_or(Logger::instance().currentSpan)),
      exceptions_(std::uncaught_exceptions()), active_(Logger::instance().enabled(level)),
      detached_(explicitParent.has_value()),
      start_(std::chrono::steady_clock::now()) {
    if (active_) {
        if (!detached_) Logger::instance().currentSpan = id_;
        Logger::instance().event(level_, name_ + ".started", fields, id_, parent_);
    }
}
LogSpan::~LogSpan() noexcept {
    if (!finished_) finish(std::uncaught_exceptions() > exceptions_ ? "failed" : "success");
}
void LogSpan::finish(const std::string& outcome, LogFields fields) noexcept {
    if (finished_) return;
    finished_ = true;
    if (!active_) return;
    try {
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start_).count();
        fields.emplace_back("outcome", outcome);
        fields.emplace_back("duration_ms", ms);
        Logger::instance().event(outcome == "failed" ? LogLevel::Error : level_, name_ + ".finished", fields, id_, parent_);
    } catch (...) { Logger::instance().warning(); }
    if (!detached_) Logger::instance().currentSpan = parent_;
}
}
