#pragma once
#include <cstdint>
#include <string>
#include <sys/types.h>

namespace pvm {
struct LogConfig {
    bool enabled = true;
    std::string directory = "/var/log/pce";
    std::string level = "info";
    std::uint64_t maxBytes = 10 * 1024 * 1024;
    unsigned archives = 5;

    // Brief:
    // Validates the logging configuration values.
    //
    // Algorithm:
    // 1. Checks directory is non-empty, starts with '/', is not just "/", is not too long,
    //    and contains no control characters.
    // 2. Checks no path component is "." or "..".
    // 3. Checks level is "info" or "debug".
    // 4. Checks maxBytes is between 16384 and 1073741824.
    // 5. Checks archives is at most 20.
    //
    // Parameters:
    // - None (uses this object's fields).
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Throws std::runtime_error with the appropriate error message on any invalid value.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - Error::invalidLoggingPath(), Error::invalidLoggingDirectory(),
    //   Error::loggingPathTraversal(), Error::invalidLoggingLevel(),
    //   Error::invalidLoggingMaxBytes(), Error::invalidLoggingArchives().
    void validate() const;
};

// No environment override: privileged executions use the same system config.
// Alternate path/owner arguments exist for isolated, unprivileged tests only.
class LogSettings {
public:
    // Brief:
    // Constructs LogSettings with a config file path and owner uid.
    //
    // Algorithm:
    // 1. Stores the path and owner.
    //
    // Parameters:
    // - path: Path to the logging config file (default "/etc/pce/config").
    // - owner: The uid that must own the config (default 0, i.e. root).
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    explicit LogSettings(std::string path = "/etc/pce/config", uid_t owner = 0);

    // Brief:
    // Loads and validates the logging configuration from the config file.
    //
    // Algorithm:
    // 1. Returns default config if the file does not exist.
    // 2. Throws if the file cannot be inspected for any other reason.
    // 3. Opens the parent directory and the config file without following symlinks.
    // 4. Validates the parent directory ownership and permissions.
    // 5. Validates the config file ownership and permissions.
    // 6. Rejects configs larger than 16384 bytes.
    // 7. Parses each line: skips blank lines and comments; requires key=value format;
    //    rejects duplicate keys; applies each key/value pair.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A validated LogConfig object.
    //
    // Errors:
    // - Throws std::runtime_error for inspection failures, permission problems,
    //   oversized config, invalid lines, duplicate keys, or invalid values.
    //
    // Side Effects:
    // - Reads the config file from disk.
    //
    // Dependencies:
    // - openLogDirectory(), trusted(), LogConfig::validate(), apply(),
    //   Error::cannotInspectLoggingConfig(), Error::cannotReadLoggingConfig(),
    //   Error::cannotInspectConfigDirectory(), Error::untrustedLoggingConfig(),
    //   Error::loggingConfigTooLarge(), Error::invalidLoggingConfigLine(),
    //   Error::duplicateLoggingKey().
    LogConfig load() const;

    // Brief:
    // Changes a single logging configuration key and persists it atomically.
    //
    // Algorithm:
    // 1. Requires the caller to be root (euid == owner).
    // 2. Opens the parent directory of the config file.
    // 3. Validates directory ownership.
    // 4. Creates/opens a lock file (.config.lock) with O_EXCL.
    // 5. Validates lock file ownership.
    // 6. Takes an exclusive non-blocking flock.
    // 7. Loads the current config, applies the key/value change, and validates.
    // 8. If changing directory or enabling logging, probes the target directory.
    // 9. Writes the new config to a temp file (.config.tmp-<pid>), syncs it.
    // 10. Renames the temp file over the config file.
    // 11. Syncs the directory.
    // 12. Cleans up the temp file on any error.
    //
    // Parameters:
    // - key: The configuration key to change (e.g. "logging.enabled").
    // - value: The new value for the key.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Throws std::runtime_error when not root, directory/lock/file problems,
    //   config busy, or write/sync/rename failures.
    //
    // Side Effects:
    // - Modifies the logging config file on disk.
    // - Creates and removes temporary files.
    // - Takes an exclusive file lock.
    //
    // Dependencies:
    // - openLogDirectory(), trusted(), probeLogDirectory(), LogConfig::load(),
    //   LogConfig::apply(), serialize(), writeAll(),
    //   Error::loggingConfigRequiresRoot(), Error::cannotOpenConfigLock(),
    //   Error::loggingConfigBusy(), Error::cannotCreateLoggingConfig(),
    //   Error::cannotPersistLoggingConfig(), Error::cannotReplaceLoggingConfig(),
    //   Error::cannotSyncConfigDirectory().
    void set(const std::string& key, const std::string& value) const;

    // Brief:
    // Returns the config file path.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the path string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    const std::string& path() const { return path_; }

private:
    std::string path_;
    uid_t owner_;
};

// Open each component without following symlinks. Caller owns returned fd.
// Brief:
// Opens a directory path component by component without following symlinks.
//
// Algorithm:
// 1. Rejects empty or non-absolute paths.
// 2. Opens "/" with O_DIRECTORY | O_NOFOLLOW.
// 3. Walks each path component with openat() using O_DIRECTORY | O_NOFOLLOW.
// 4. Rejects "." and ".." components.
// 5. Returns the final directory file descriptor.
//
// Parameters:
// - path: The absolute directory path to open.
//
// Returns:
// - A file descriptor for the opened directory.
//
// Errors:
// - Throws std::runtime_error for invalid paths, cannot open root, inaccessible directories,
//   or unsafe path components.
//
// Side Effects:
// - Opens file descriptors (caller must close them).
//
// Dependencies:
// - open(), openat(), std::filesystem::path,
//   Error::absoluteDirectoryRequired(), Error::cannotOpenRootDirectory(),
//   Error::logDirectoryInaccessible(), Error::unsafeDirectoryPath().
int openLogDirectory(const std::string& path);

// Brief:
// Probes a log directory for safety and writability.
//
// Algorithm:
// 1. Opens the directory via openLogDirectory().
// 2. Checks directory permissions (no other-user access).
// 3. Creates a uniquely named probe file with O_EXCL and removes it.
// 4. Fails if the probe file cannot be created or removed.
//
// Parameters:
// - path: The log directory path to probe.
//
// Returns:
// - Nothing.
//
// Errors:
// - Throws std::runtime_error for unsafe permissions or unwritable directory.
//
// Side Effects:
// - Creates and deletes a temporary probe file in the directory.
//
// Dependencies:
// - openLogDirectory(), getpid(), openat(), unlinkat(),
//   Error::unsafeLogDirectoryPermissions(), Error::logDirectoryNotWritable(),
//   Error::cannotRemoveLogProbe().
void probeLogDirectory(const std::string& path);
}
