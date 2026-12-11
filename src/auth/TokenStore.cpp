#include <pvm/logging/Logger.hpp>
#include <pvm/auth/TokenStore.hpp>
#include <pvm/core/Error.hpp>

#include <cstdlib>
#include <cerrno>
#include <fstream>
#include <stdexcept>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace std;

namespace pvm {

// ~/.config/pce/token
static string tokenFilePath() {
    const char* home = getenv("HOME");

    if (home == nullptr || *home == '\0') {
        throw runtime_error(Error::homeNotSet());
    }

    return string(home) + "/.config/pce/token";
}

string TokenStore::load() {
    LogSpan load("auth.token_load", LogLevel::Debug);
    string token;

    ifstream file;
    try { file.open(tokenFilePath()); }
    catch (const std::exception&) { throw TokenUnavailable(); }
    file >> token;

    if (token.empty()) {
        throw TokenUnavailable();
    }

    return token;
}

void TokenStore::clear() {
    if (::unlink(tokenFilePath().c_str()) && errno != ENOENT)
        throw runtime_error(Error::cannotRemoveToken());
}
std::string TokenStore::revision() {
    struct stat info{};
    if (::stat(tokenFilePath().c_str(), &info)) return "missing";
    return to_string(info.st_dev) + ":" + to_string(info.st_ino) + ":" + to_string(info.st_size)
        + ":" + to_string(info.st_mtim.tv_sec) + ":" + to_string(info.st_mtim.tv_nsec)
        + ":" + to_string(info.st_ctim.tv_sec) + ":" + to_string(info.st_ctim.tv_nsec);
}

namespace {
struct Descriptor {
    int fd;
    explicit Descriptor(int value) : fd(value) {}
    ~Descriptor() {
        if (fd >= 0)
            ::close(fd);
    }
    Descriptor(const Descriptor &) = delete;
    Descriptor &operator=(const Descriptor &) = delete;
};
bool ownedDirectory(int fd, bool privateMode) {
    struct stat info{};
    if (fd < 0 || ::fstat(fd, &info) || !S_ISDIR(info.st_mode) || info.st_uid != ::geteuid())
        return false;
    return privateMode ? ::fchmod(fd, 0700) == 0 : (info.st_mode & 0022) == 0;
}
int syncFile(int fd) {
    int result;
    do {
        result = ::fsync(fd);
    } while (result && errno == EINTR);
    return result;
}
// Keep cleanup descriptor-relative as well: changing a pathname cannot redirect
// the write, rename, or cleanup to another directory.
struct TemporaryToken {
    int directory;
    string name;
    ~TemporaryToken() {
        if (!name.empty())
            ::unlinkat(directory, name.c_str(), 0);
    }
};
} // namespace

void TokenStore::save(const string &token) {
    LogSpan save("auth.token_save", LogLevel::Debug);
    const string path = tokenFilePath();
    string homePath = getenv("HOME");
    while (homePath.size() > 1 && homePath.back() == '/')
        homePath.pop_back();
    const auto openFailure = [&]() { throw runtime_error(Error::tokenOpenFailed(path)); };
    const auto writeFailure = [&]() { throw runtime_error(Error::tokenWriteFailed(path)); };

    // HOME is the caller's configured trust anchor. Do not follow a final
    // symlink at any of these three directory boundaries, or share a writable
    // directory with another uid. root/manage each use their own HOME.
    Descriptor home(::open(homePath.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
    if (!ownedDirectory(home.fd, false))
        openFailure();
    const bool madeConfig = ::mkdirat(home.fd, ".config", 0700) == 0;
    if (!madeConfig && errno != EEXIST)
        openFailure();
    Descriptor config(
        ::openat(home.fd, ".config", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
    if (!ownedDirectory(config.fd, false))
        openFailure();
    if (madeConfig && syncFile(home.fd))
        openFailure();
    const bool madePce = ::mkdirat(config.fd, "pce", 0700) == 0;
    if (!madePce && errno != EEXIST)
        openFailure();
    Descriptor directory(
        ::openat(config.fd, "pce", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
    if (!ownedDirectory(directory.fd, true))
        openFailure();
    if (madePce && syncFile(config.fd))
        openFailure();

    TemporaryToken temporary{directory.fd, {}};
    Descriptor file(-1);
    // O_EXCL, not unpredictability, provides safety. Stale files after SIGKILL
    // are never reused or followed. The directory is already private (0700).
    for (unsigned attempt = 0; attempt < 128; ++attempt) {
        string candidate = ".token-" + to_string(::getpid()) + "-" + to_string(attempt);
        file.fd = ::openat(directory.fd, candidate.c_str(),
                           O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (file.fd >= 0) {
            temporary.name = std::move(candidate);
            break;
        }
        if (errno != EEXIST)
            openFailure();
    }
    if (file.fd < 0)
        openFailure();
    if (::fchmod(file.fd, 0600))
        writeFailure();
    const string content = token + "\n";
    size_t offset = 0;
    while (offset < content.size()) {
        ssize_t count = ::write(file.fd, content.data() + offset, content.size() - offset);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            writeFailure();
        offset += static_cast<size_t>(count);
    }
    if (syncFile(file.fd))
        writeFailure();
    // Linux close must not be retried after EINTR (the fd has been released).
    int fd = file.fd;
    file.fd = -1;
    if (::close(fd))
        writeFailure();
    if (::renameat(directory.fd, temporary.name.c_str(), directory.fd, "token"))
        writeFailure();
    temporary.name.clear(); // Commit point: readers now see the entire new token.
    if (syncFile(directory.fd))
        throw runtime_error(Error::tokenDurabilityFailed());
}

} // namespace pvm
