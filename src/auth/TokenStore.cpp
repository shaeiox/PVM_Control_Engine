#include <pvm/auth/TokenStore.hpp>

#include <cstdlib>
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

// ~/.config/sbell-client/token
static string tokenFilePath() {
    const char* home = getenv("HOME");

    if (home == nullptr || *home == '\0') {
        throw runtime_error("HOME is not set; cannot locate the token file");
    }

    return string(home) + "/.config/sbell-client/token";
}

string TokenStore::load() {
    string token;

    ifstream file(tokenFilePath());
    file >> token;

    if (token.empty()) {
        throw runtime_error(
            "Not logged in. Please run 'sbell-client login <username>' first."
        );
    }

    return token;
}

void TokenStore::save(const string& token) {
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
