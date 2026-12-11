#pragma once

#include <string>
#include <cstddef>
#include <pvm/sbell/SbellClient.hpp>
#include <vector>

namespace pvm {

class CliApp {
public:
    explicit CliApp(std::size_t queryConcurrency = SbellClient::defaultQueryConcurrency,
                    InventorySink* inventory = nullptr, PromptReader* prompts = nullptr)
        : queryConcurrency_(queryConcurrency), inventory_(inventory), prompts_(prompts) {}
    // Parses the arguments, runs the matching command
    // and returns the exit code.
    int run(int argc, char* argv[]);

private:
    std::size_t queryConcurrency_;
    InventorySink* inventory_;
    PromptReader* prompts_;
    int runSbellCommand(const std::vector<std::string>& args);
    int unknownCommand(const std::string& name);
};

}
