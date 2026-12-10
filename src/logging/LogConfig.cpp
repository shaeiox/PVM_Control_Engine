#include <pvm/logging/LogConfig.hpp>
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <filesystem>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace pvm {
namespace {
struct Fd {
    int fd;
    explicit Fd(int value) : fd(value) {}
    ~Fd() { if (fd >= 0) ::close(fd); }
};
[[noreturn]] void fail(const char* message) { throw std::runtime_error(message); }
std::uint64_t number(const std::string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos)
        fail("Logging limit must be a positive decimal integer (archives may be zero)");
    std::size_t end = 0;
    auto value = std::stoull(text, &end);
    if (end != text.size()) fail("Invalid logging limit");
    return value;
}
void apply(LogConfig& c, const std::string& key, const std::string& value) {
    if (key == "logging.enabled") {
        if (value != "true" && value != "false") fail("logging.enabled must be true or false");
        c.enabled = value == "true";
    } else if (key == "logging.directory") c.directory = value;
    else if (key == "logging.level") c.level = value;
    else if (key == "logging.max_bytes") c.maxBytes = number(value);
    else if (key == "logging.archives") {
        auto n = number(value);
        if (n > 20) fail("logging.archives must be between 0 and 20");
        c.archives = static_cast<unsigned>(n);
    } else fail("Unknown logging configuration key");
    c.validate();
}
std::string serialize(const LogConfig& c) {
    return "logging.enabled=" + std::string(c.enabled ? "true" : "false")
        + "\nlogging.directory=" + c.directory + "\nlogging.level=" + c.level
        + "\nlogging.max_bytes=" + std::to_string(c.maxBytes)
        + "\nlogging.archives=" + std::to_string(c.archives) + "\n";
}
void writeAll(int fd, const std::string& data) {
    std::size_t pos = 0;
    while (pos < data.size()) {
        ssize_t n = ::write(fd, data.data() + pos, data.size() - pos);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) fail("Cannot write logging configuration");
        pos += static_cast<std::size_t>(n);
    }
}
void trusted(const struct stat& s, uid_t owner, bool directory) {
    if (s.st_uid != owner || (s.st_mode & 0022)
        || (directory ? !S_ISDIR(s.st_mode) : (!S_ISREG(s.st_mode) || s.st_nlink != 1)))
        fail("Logging configuration must be owner-controlled and not group/world writable");
}
}
void LogConfig::validate() const {
    if (directory.empty() || directory[0] != '/' || directory == "/"
        || directory.size() > 4096 || directory.find_first_of("\n\r\0", 0, 3) != std::string::npos)
        fail("Logging directory must be an absolute, non-root path without control characters");
    for (unsigned char c : directory) if (c < 32 || c == 127) fail("Invalid logging directory");
    for (const auto& part : std::filesystem::path(directory))
        if (part == ".." || part == ".") fail("Logging directory cannot contain . or .. components");
    if (level != "info" && level != "debug") fail("logging.level must be info or debug");
    if (maxBytes < 16384 || maxBytes > 1024ULL * 1024 * 1024)
        fail("logging.max_bytes must be between 16384 and 1073741824");
    if (archives > 20) fail("logging.archives must be between 0 and 20");
}
int openLogDirectory(const std::string& path) {
    if (path.empty() || path[0] != '/') fail("Expected absolute directory path");
    int fd = ::open("/", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) fail("Cannot open root directory");
    for (const auto& part : std::filesystem::path(path).relative_path()) {
        std::string name = part.string();
        if (name.empty()) continue;
        if (name == "." || name == "..") { ::close(fd); fail("Unsafe directory path"); }
        int next = ::openat(fd, name.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        ::close(fd);
        if (next < 0) fail("Directory is missing, inaccessible or contains a symlink");
        fd = next;
    }
    return fd;
}
void probeLogDirectory(const std::string& path) {
    Fd dir(openLogDirectory(path));
    struct stat s{};
    if (::fstat(dir.fd, &s) || (s.st_mode & 0007))
        fail("Log directory must not grant access to other users; use mode 2770");
    // O_EXCL avoids altering an existing file. This probe is not a log record.
    std::string name = ".pce-probe-" + std::to_string(::getpid());
    Fd probe(::openat(dir.fd, name.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600));
    if (probe.fd < 0) fail("Log directory is not writable");
    if (::unlinkat(dir.fd, name.c_str(), 0)) fail("Cannot remove log directory probe");
}
LogSettings::LogSettings(std::string path, uid_t owner) : path_(std::move(path)), owner_(owner) {}
LogConfig LogSettings::load() const {
    LogConfig c;
    // Missing configuration uses documented defaults; other failures are not ignored.
    struct stat entry{};
    if (::lstat(path_.c_str(), &entry)) {
        if (errno == ENOENT) return c;
        fail("Cannot inspect logging configuration");
    }
    Fd dir(openLogDirectory(std::filesystem::path(path_).parent_path().string()));
    Fd file(::openat(dir.fd, std::filesystem::path(path_).filename().c_str(),
                    O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK));
    if (file.fd < 0) fail("Cannot read logging configuration");
    struct stat s{};
    if (::fstat(dir.fd, &s)) fail("Cannot inspect configuration directory");
    trusted(s, owner_, true);
    if (::fstat(file.fd, &s)) fail("Cannot inspect logging configuration");
    trusted(s, owner_, false);
    if (s.st_size > 16384) fail("Logging configuration is too large");
    std::string text;
    char buffer[4096];
    while (true) {
        ssize_t n = ::read(file.fd, buffer, sizeof(buffer));
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) fail("Cannot read logging configuration");
        if (n == 0) break;
        text.append(buffer, static_cast<std::size_t>(n));
        if (text.size() > 16384) fail("Logging configuration is too large");
    }
    std::istringstream input(text);
    std::set<std::string> keys;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) fail("Invalid logging configuration line");
        auto key = line.substr(0, eq);
        if (!keys.insert(key).second) fail("Duplicate logging configuration key");
        apply(c, key, line.substr(eq + 1));
    }
    return c;
}
void LogSettings::set(const std::string& key, const std::string& value) const {
    if (::geteuid() != owner_) fail("Changing system logging settings requires root");
    const auto path = std::filesystem::path(path_);
    Fd dir(openLogDirectory(path.parent_path().string()));
    struct stat s{};
    if (::fstat(dir.fd, &s)) fail("Cannot inspect configuration directory");
    trusted(s, owner_, true);
    Fd lock(::openat(dir.fd, ".config.lock", O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, 0600));
    if (lock.fd < 0 || ::fstat(lock.fd, &s)) fail("Cannot open configuration lock");
    trusted(s, owner_, false);
    if (::flock(lock.fd, LOCK_EX | LOCK_NB)) fail("Logging configuration is being changed; retry");
    auto c = load();
    apply(c, key, value);
    if (key == "logging.directory" || (key == "logging.enabled" && c.enabled))
        probeLogDirectory(c.directory);
    std::string temp = ".config.tmp-" + std::to_string(::getpid());
    Fd file(::openat(dir.fd, temp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600));
    if (file.fd < 0) fail("Cannot create temporary logging configuration");
    try {
        writeAll(file.fd, serialize(c));
        if (::fchmod(file.fd, 0644) || ::fsync(file.fd)) fail("Cannot persist logging configuration");
        if (::renameat(dir.fd, temp.c_str(), dir.fd, path.filename().c_str()))
            fail("Cannot replace logging configuration");
        if (::fsync(dir.fd)) fail("Cannot sync configuration directory");
    } catch (...) { ::unlinkat(dir.fd, temp.c_str(), 0); throw; }
}
}
