#pragma once

namespace pvm {

class HelpCommand {
public:
    // Prints the full help to stdout.
    int run();

    // Prints the short usage to stderr (used after an input error).
    void printUsage();
};

}
