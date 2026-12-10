#pragma once

#include <string>
#include <vector>

namespace pvm {

class CliApp {
public:
    // Parses the arguments, runs the matching command
    // and returns the exit code.
    int run(int argc, char* argv[]);

private:
    int runSbellCommand(const std::vector<std::string>& args);
    int unknownCommand(const std::string& name);
};

}
