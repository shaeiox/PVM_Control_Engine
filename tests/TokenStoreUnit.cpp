// Linux linker wrappers inject syscall failures without production test hooks.
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <pvm/auth/TokenStore.hpp>
#include <pvm/core/Error.hpp>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
using pvm::TokenStore;
namespace fs = std::filesystem;
namespace {
enum class Fault {
    None,
    Write,
    Zero,
    ShortEintr,
    SyncEintr,
    Chmod,
    FileChmod,
    Sync,
    Close,
    Rename,
    DirectorySync,
    Interrupt
};
Fault fault = Fault::None;
int calls = 0;
void check(bool value, const char *label) {
    if (!value)
        throw std::runtime_error(label);
}
bool directory(int fd) {
    struct stat s{};
    return !::fstat(fd, &s) && S_ISDIR(s.st_mode);
}
bool regular(int fd) {
    struct stat s{};
    return !::fstat(fd, &s) && S_ISREG(s.st_mode);
}
int failure() {
    errno = EIO;
    return -1;
}
std::string contents(const fs::path &path) {
    std::ifstream f(path);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
mode_t mode(const fs::path &path) {
    struct stat s{};
    check(::stat(path.c_str(), &s) == 0, "stat");
    return s.st_mode & 0777;
}
void noStaging(const fs::path &dir) {
    for (const auto &entry : fs::directory_iterator(dir))
        check(entry.path().filename() == "token", "staging file leaked on handled failure");
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("expected token operation to fail");
}
struct Home {
    fs::path path;
    std::string previous;
    bool hadHome;
    Home() : hadHome(std::getenv("HOME") != nullptr) {
        if (hadHome)
            previous = std::getenv("HOME");
        char pattern[] = "/tmp/pce-token-unit-XXXXXX";
        const char *created = ::mkdtemp(pattern);
        check(created != nullptr, "mkdtemp");
        path = created;
        check(::setenv("HOME", path.c_str(), 1) == 0, "setenv");
    }
    ~Home() {
        fault = Fault::None;
        if (hadHome)
            ::setenv("HOME", previous.c_str(), 1);
        else
            ::unsetenv("HOME");
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};
} // namespace
extern "C" {
ssize_t __real_write(int, const void *, size_t);
int __real_fchmod(int, mode_t);
int __real_fsync(int);
int __real_close(int);
int __real_renameat(int, const char *, int, const char *);
ssize_t __wrap_write(int fd, const void *data, size_t size) {
    if (regular(fd)) {
        if (fault == Fault::Write) {
            if (calls++ == 0)
                return __real_write(fd, data, std::min(size, size_t{3}));
            return failure();
        }
        if (fault == Fault::Zero)
            return 0;
        if (fault == Fault::ShortEintr) {
            if (calls++ == 0) {
                errno = EINTR;
                return -1;
            }
            size = std::min(size, size_t{3});
        }
        if (fault == Fault::Interrupt) {
            auto result = __real_write(fd, data, std::min(size, size_t{3}));
            ::raise(SIGSTOP);
            return result;
        }
    }
    return __real_write(fd, data, size);
}
int __wrap_fchmod(int fd, mode_t permissions) {
    if (fault == Fault::Chmod || (fault == Fault::FileChmod && regular(fd)))
        return failure();
    return __real_fchmod(fd, permissions);
}
int __wrap_fsync(int fd) {
    if (fault == Fault::Sync && regular(fd))
        return failure();
    if (fault == Fault::DirectorySync && directory(fd))
        return failure();
    if (fault == Fault::SyncEintr && calls++ < 2) {
        errno = EINTR;
        return -1;
    }
    return __real_fsync(fd);
}
int __wrap_close(int fd) {
    const bool fail = fault == Fault::Close && regular(fd);
    const int result = __real_close(fd);
    return fail ? failure() : result;
}
int __wrap_renameat(int oldfd, const char *oldname, int newfd, const char *newname) {
    if (fault == Fault::Rename)
        return failure();
    return __real_renameat(oldfd, oldname, newfd, newname);
}
}
int main() {
    try {
        Home home;
        const auto dir = home.path / ".config/pce";
        const auto token = dir / "token";
        const auto originalMask = ::umask(0000);
        TokenStore::save("OLD_TOKEN");
        ::umask(originalMask);
        check(mode(dir) == 0700 && mode(token) == 0600, "private on creation");
        check(contents(token) == "OLD_TOKEN\n" && TokenStore::load() == "OLD_TOKEN",
              "initial save/load");
        auto revision = TokenStore::revision();
        ::chmod(token.c_str(), 0666);
        ::chmod(dir.c_str(), 0755);
        fault = Fault::ShortEintr;
        calls = 0;
        TokenStore::save("NEW_TOKEN_LONG_ENOUGH");
        fault = Fault::None;
        check(TokenStore::load() == "NEW_TOKEN_LONG_ENOUGH", "short writes and EINTR retried");
        check(mode(dir) == 0700 && mode(token) == 0600, "permissions tightened");
        check(TokenStore::revision() != revision, "revision changes on replacement");
        noStaging(dir);
        fault = Fault::SyncEintr;
        calls = 0;
        TokenStore::save("SYNC_RETRIED");
        fault = Fault::None;
        check(TokenStore::load() == "SYNC_RETRIED" && calls >= 3, "fsync EINTR retried");
        for (auto failureMode : {Fault::Write, Fault::Zero, Fault::Chmod, Fault::FileChmod,
                                 Fault::Sync, Fault::Close, Fault::Rename}) {
            const auto before = contents(token);
            revision = TokenStore::revision();
            fault = failureMode;
            calls = 0;
            rejects([] { TokenStore::save("REPLACEMENT"); });
            fault = Fault::None;
            check(contents(token) == before && TokenStore::revision() == revision,
                  "failure preserved previous token");
            noStaging(dir);
        }
        fault = Fault::DirectorySync;
        bool durabilityError = false;
        try {
            TokenStore::save("COMMITTED");
        } catch (const std::runtime_error &e) {
            durabilityError = std::string(e.what()) == pvm::Error::tokenDurabilityFailed();
        }
        fault = Fault::None;
        check(durabilityError && TokenStore::load() == "COMMITTED",
              "post-rename durability is explicit");
        noStaging(dir);

        // Never truncate a symlink target or an inode shared by a hard link.
        const auto other = home.path / "other";
        std::ofstream(other) << "UNTOUCHED";
        fs::remove(token);
        fs::create_symlink(other, token);
        TokenStore::save("SYMLINK_REPLACED");
        check(!fs::is_symlink(token) && contents(other) == "UNTOUCHED",
              "token symlink not followed");
        fs::remove(token);
        fs::create_hard_link(other, token);
        TokenStore::save("HARDLINK_REPLACED");
        check(contents(other) == "UNTOUCHED", "hardlink target not truncated");

        fs::rename(dir, home.path / "saved-pce");
        fs::create_directory_symlink(home.path / "saved-pce", dir);
        rejects([] { TokenStore::save("BAD"); });
        fs::remove(dir);
        fs::rename(home.path / "saved-pce", dir);
        fs::rename(home.path / ".config", home.path / "saved-config");
        fs::create_directory_symlink(home.path / "saved-config", home.path / ".config");
        rejects([] { TokenStore::save("BAD"); });
        fs::remove(home.path / ".config");
        fs::rename(home.path / "saved-config", home.path / ".config");
        ::chmod((home.path / ".config").c_str(), 0777);
        rejects([] { TokenStore::save("BAD"); });
        ::chmod((home.path / ".config").c_str(), 0700);

        if (::geteuid() == 0) {
            check(::chown(dir.c_str(), 65534, 65534) == 0, "test directory ownership");
            rejects([] { TokenStore::save("BAD"); });
            check(::chown(dir.c_str(), 0, 0) == 0, "restore ownership");
        }

        const auto homeLink = home.path / "home-link";
        fs::create_directory_symlink(home.path, homeLink);
        ::setenv("HOME", (homeLink.string() + "/").c_str(), 1);
        rejects([] { TokenStore::save("BAD"); });
        ::setenv("HOME", home.path.c_str(), 1);
        fs::remove(homeLink);

        // SIGKILL during a partial write leaves old token intact, private staging
        // only. Do not claim cleanup is possible after an uncatchable signal.
        const auto before = contents(token);
        auto child = ::fork();
        check(child >= 0, "fork");
        if (!child) {
            fault = Fault::Interrupt;
            TokenStore::save("INTERRUPTED");
            _exit(2);
        }
        int status = 0;
        check(::waitpid(child, &status, WUNTRACED) == child && WIFSTOPPED(status),
              "child paused during write");
        ::kill(child, SIGKILL);
        check(::waitpid(child, &status, 0) == child && WIFSIGNALED(status), "child killed/reaped");
        check(contents(token) == before, "hard interruption preserves old token");
        for (const auto &entry : fs::directory_iterator(dir)) {
            if (entry.path() == token)
                continue;
            check(mode(entry.path()) == 0600, "interrupted staging stays private");
            fs::remove(entry.path());
        }
        TokenStore::save("AFTER_INTERRUPT");
        noStaging(dir);

        const std::string a(8192, 'A'), b(8192, 'B');
        TokenStore::save(a);
        child = ::fork();
        check(child >= 0, "writer fork");
        if (!child) {
            try {
                for (int i = 0; i < 40; ++i)
                    TokenStore::save(i % 2 ? a : b);
            } catch (...) {
                _exit(2);
            }
            _exit(0);
        }
        bool whole = true;
        for (int i = 0; i < 300; ++i) {
            auto value = TokenStore::load();
            whole = whole && (value == a || value == b);
        }
        check(::waitpid(child, &status, 0) == child && WIFEXITED(status) &&
                  WEXITSTATUS(status) == 0,
              "writer completed");
        check(whole, "readers observe only complete tokens");
        TokenStore::clear();
        rejects([] { TokenStore::load(); });
        std::cout << "Token atomicity, permissions, faults and interruption passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
