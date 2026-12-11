#include <pvm/logging/Logger.hpp>
#include <pvm/auth/TokenStore.hpp>
#include <pvm/core/Error.hpp>

#include <cstdlib>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace std;

namespace fs = std::filesystem;

namespace pvm {

// ~/.config/pce/token
static string tokenFilePath() {
    const char* home = getenv("HOME");

    if (home == nullptr || *home == '\0') {
        throw runtime_error("HOME is not set; cannot locate the token file");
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
        throw runtime_error("Cannot remove local token");
}
std::string TokenStore::revision() {
    struct stat info{};
    if (::stat(tokenFilePath().c_str(), &info)) return "missing";
    return to_string(info.st_dev) + ":" + to_string(info.st_ino) + ":" + to_string(info.st_size)
        + ":" + to_string(info.st_mtim.tv_sec) + ":" + to_string(info.st_mtim.tv_nsec)
        + ":" + to_string(info.st_ctim.tv_sec) + ":" + to_string(info.st_ctim.tv_nsec);
}

void TokenStore::save(const string& token) {
    LogSpan save("auth.token_save", LogLevel::Debug);
    const string path = tokenFilePath();
    const fs::path dir = fs::path(path).parent_path();

    fs::create_directories(dir);
    fs::permissions(dir, fs::perms::owner_all); // 0700

    // Mode 0600 at creation time: the token is never readable by other
    // users, not even for the moment between creating and chmod-ing it.
    int fd = open(
        path.c_str(),
        O_WRONLY | O_CREAT | O_TRUNC,
        S_IRUSR | S_IWUSR
    );

    if (fd == -1) {
        throw runtime_error("Failed to open token file: " + path);
    }

    // In case the file already existed with wider permissions.
    fchmod(fd, S_IRUSR | S_IWUSR);

    string content = token + "\n";

    ssize_t written = write(fd, content.c_str(), content.size());

    close(fd);

    if (written != (ssize_t) content.size()) {
        throw runtime_error("Failed to write token file: " + path);
    }
}

}
