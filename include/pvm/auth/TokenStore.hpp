#pragma once

#include <string>

namespace pvm {

// Keeps the session token in a file only readable by the current user,
// so later commands can reuse it without logging in again.
class TokenStore {
public:
    // Brief:
    // Reads the stored session token from the token file.
    //
    // Algorithm:
    // 1. Locates the token file at ~/.config/pce/token using the HOME environment variable.
    // 2. Opens and reads the file content as a single whitespace-separated token string.
    // 3. Returns the token string when it is non-empty.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - The stored session token string.
    //
    // Errors:
    // - Throws TokenUnavailable if HOME is not set, the file cannot be opened, or the token is empty.
    //
    // Side Effects:
    // - Reads the token file from disk.
    //
    // Dependencies:
    // - Uses tokenFilePath() which reads the HOME environment variable.
    static std::string load();

    // Brief:
    // Deletes the stored token file from disk.
    //
    // Algorithm:
    // 1. Locates the token file at ~/.config/pce/token.
    // 2. Calls unlink() to remove the file.
    // 3. Ignores the error if the file does not already exist.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Throws std::runtime_error if the file cannot be removed for any reason other than not existing.
    //
    // Side Effects:
    // - Deletes the token file from disk.
    static void clear();

    // Brief:
    // Returns a revision string derived from the token file's filesystem metadata.
    //
    // Algorithm:
    // 1. Calls stat() on the token file at ~/.config/pce/token.
    // 2. If the file does not exist, returns "missing".
    // 3. Otherwise combines device, inode, size, modification time, and change time into a colon-separated string.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A colon-separated revision string, or "missing" when the token file does not exist.
    //
    // Errors:
    // - None. Never throws.
    //
    // Side Effects:
    // - Reads filesystem metadata of the token file.
    //
    // Dependencies:
    // - Uses tokenFilePath() which reads the HOME environment variable.
    // Local stat-based revision, no token contents. Used at shell prompt boundaries.
    static std::string revision();

    // Brief:
    // Atomically writes the session token to the token file with restricted permissions.
    //
    // Algorithm:
    // 1. Validates that HOME, ~/.config, and ~/.config/pce are directories owned by the current user and not symlinks.
    // 2. Creates ~/.config (0700) and ~/.config/pce (0700) if they do not exist.
    // 3. Syncs the parent directories to disk after creating them.
    // 4. Creates a uniquely named staging file (.token-<pid>-<attempt>) with O_EXCL and 0600 permissions.
    // 5. Writes the token followed by a newline into the staging file.
    // 6. Syncs the staging file to disk, closes it, and renames it to "token".
    // 7. Syncs the directory to make the rename durable.
    //
    // Parameters:
    // - token: The session token string to save.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Throws std::runtime_error if any directory check, file creation, write, sync, close, or rename fails.
    //
    // Side Effects:
    // - Creates or modifies directories and files under ~/.config/pce.
    // - Writes the token to disk.
    // - May leave a private .token-* staging file if the process is killed before commit.
    //
    // Dependencies:
    // - Uses tokenFilePath() which reads the HOME environment variable.
    // Atomic replacement, 0700 directory/0600 file. Requires owned, non-shared
    // HOME/.config and rejects directory symlinks. Failures before rename leave
    // the old token intact; a directory-sync failure reports uncertain durability
    // after replacement. A hard kill may leave a private .token-* staging file.
    static void save(const std::string& token);
};

}
