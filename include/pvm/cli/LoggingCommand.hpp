#pragma once
#include <pvm/logging/LogConfig.hpp>
#include <string>
#include <vector>
namespace pvm {
class LoggingCommand {
public:
    // Brief:
    // Handles logging and configuration commands: `logs status`, `logs enable`,
    // `logs disable`, `logs level <info|debug>`, `config show`, `config set <key> <value>`.
    //
    // Algorithm:
    // 1. If args is {"config", "show"}: loads and displays the config, returns 0.
    // 2. If args is {"logs", "status"}: loads the config, probes the log directory,
    //    lists log files and their sizes, checks safety, and returns 0 or 1.
    // 3. Otherwise parses args into a key/value pair:
    //    - {"logs", "enable"} -> logging.enabled=true
    //    - {"logs", "disable"} -> logging.enabled=false
    //    - {"logs", "level", <value>} -> logging.level=<value>
    //    - {"config", "set", <key>, <value>} -> <key>=<value>
    // 4. Calls settings.set(key, value) to persist the change.
    // 5. Logs a config_changed event.
    // 6. Prints informational messages and returns 0.
    //
    // Parameters:
    // - args: The command argument list.
    // - settings: The LogSettings for reading/writing the config.
    //
    // Returns:
    // - 0 on success, 1 on status-check failure, 2 on usage error (thrown).
    //
    // Errors:
    // - Throws std::runtime_error when args do not match any known pattern (Error::loggingUsage()).
    // - May throw from settings.set() for permission or file errors.
    //
    // Side Effects:
    // - Reads and writes the logging config file.
    // - Probes the log directory (creates/removes a probe file).
    // - Writes to stdout.
    //
    // Dependencies:
    // - LogSettings::load(), LogSettings::set(), probeLogDirectory(), openLogDirectory(),
    //   Logger::instance(), Error::loggingUsage(), Error::loggingStatusFailure(),
    //   Error::unsafeLogFile().
    static int run(const std::vector<std::string>& args, const LogSettings& settings);
};
}
