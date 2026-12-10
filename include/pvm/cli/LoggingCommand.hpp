#pragma once
#include <pvm/logging/LogConfig.hpp>
#include <string>
#include <vector>
namespace pvm {
class LoggingCommand {
public:
    static int run(const std::vector<std::string>& args, const LogSettings& settings);
};
}
