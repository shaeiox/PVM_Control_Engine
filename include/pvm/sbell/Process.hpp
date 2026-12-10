#pragma once

#include <string>
#include <vector>

namespace pvm {

struct ProcessResult {
    std::string output;
    int exitCode;
};

class Process {
public:
    static ProcessResult run(const std::vector<std::string>& args);
};

}
