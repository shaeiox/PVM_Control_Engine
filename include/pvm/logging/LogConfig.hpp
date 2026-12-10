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
    void validate() const;
};

// No environment override: privileged executions use the same system config.
// Alternate path/owner arguments exist for isolated, unprivileged tests only.
class LogSettings {
public:
    explicit LogSettings(std::string path = "/etc/pce/config", uid_t owner = 0);
    LogConfig load() const;
    void set(const std::string& key, const std::string& value) const;
    const std::string& path() const { return path_; }
private:
    std::string path_;
    uid_t owner_;
};

// Open each component without following symlinks. Caller owns returned fd.
int openLogDirectory(const std::string& path);
void probeLogDirectory(const std::string& path);
}
