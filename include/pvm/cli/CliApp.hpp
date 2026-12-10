#pragma once

#include <string>
#include <cstddef>
#include <pvm/sbell/SbellClient.hpp>
#include <vector>

namespace pvm {

class CliApp {
public:
    explicit CliApp(std::size_t queryConcurrency = SbellClient::defaultQueryConcurrency)
        : queryConcurrency_(queryConcurrency) {}
    // Parses the arguments, runs the matching command
    // and returns the exit code.
    int run(int argc, char* argv[]);

private:
    std::size_t queryConcurrency_;
    int runSbellCommand(const std::vector<std::string>& args);
    int unknownCommand(const std::string& name);
};

}
