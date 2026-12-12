#include <pvm/core/Error.hpp>
#include <pvm/cli/LoggingCommand.hpp>
#include <pvm/logging/Logger.hpp>
#include <filesystem>
#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

namespace pvm {
namespace {
void show(const LogConfig& c, const LogSettings& settings) {
    std::cout << "config=" << settings.path()
        << "\nlogging.enabled=" << (c.enabled ? "true" : "false")
        << "\nlogging.directory=" << c.directory
        << "\nlogging.level=" << c.level
        << "\nlogging.max_bytes=" << c.maxBytes
        << "\nlogging.archives=" << c.archives
        << "\nlogging.budget_bytes=" << c.maxBytes * (c.archives + 1ULL) << '\n';
}
}
int LoggingCommand::run(const std::vector<std::string>& args, const LogSettings& settings) {
    if (args == std::vector<std::string>{"config", "show"}) {
        show(settings.load(), settings);
        return 0;
    }
    if (args == std::vector<std::string>{"logs", "status"}) {
        auto c = settings.load();
        show(c, settings);
        try {
            probeLogDirectory(c.directory);
            int dir = openLogDirectory(c.directory);
            std::uint64_t bytes = 0;
            unsigned files = 0;
            bool safe = true;
            for (unsigned i = 0; i <= 20; ++i) {
                auto name = i == 0 ? std::string("pce.log") : "pce.log." + std::to_string(i);
                struct stat s{};
                if (::fstatat(dir, name.c_str(), &s, AT_SYMLINK_NOFOLLOW) == 0) {
                    if (!S_ISREG(s.st_mode) || s.st_nlink != 1) { safe = false; continue; }
                    bytes += s.st_size;
                    ++files;
                }
            }
            ::close(dir);
            std::cout << "directory_writable=true\nmanaged_files=" << files << "\nmanaged_bytes=" << bytes << '\n';
            if (!safe) throw std::runtime_error(Error::unsafeLogFile());
            std::cout << "current_run_logging=" << (Logger::instance().enabled() ? "active" : "inactive") << '\n';
            return c.enabled && Logger::instance().config().enabled && !Logger::instance().enabled() ? 1 : 0;
        } catch (const std::exception& e) {
            std::cout << "directory_ready=false\n";
            Error::show(Error::loggingStatusFailure(e.what()));
            return 1;
        }
    }
    std::string key, value;
    if (args.size() == 2 && args[0] == "logs" && (args[1] == "enable" || args[1] == "disable")) {
        key = "logging.enabled";
        value = args[1] == "enable" ? "true" : "false";
    } else if (args.size() == 3 && args[0] == "logs" && args[1] == "level") {
        key = "logging.level";
        value = args[2];
    } else if (args.size() == 4 && args[0] == "config" && args[1] == "set") {
        key = args[2]; value = args[3];
    } else {
        throw std::runtime_error(Error::loggingUsage());
    }
    settings.set(key, value);
    // Only allowlisted configuration keys, never arbitrary values/paths.
    Logger::instance().event(LogLevel::Info, "logging.config_changed", {{"key", key}});
    std::cout << "Logging settings saved. Effective for the next command or invocation; in-flight commands retain their settings.\n";
    if (key == "logging.directory")
        std::cout << "Existing logs remain in the previous directory; no files were moved or deleted.\n";
    if (key == "logging.enabled" && value == "false")
        std::cout << "Logging disabled for subsequent commands and invocations. Existing logs were not deleted.\n";
    return 0;
}
}
