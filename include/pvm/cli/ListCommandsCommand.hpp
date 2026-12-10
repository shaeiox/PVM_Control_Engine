#pragma once

namespace pvm {

class ListCommandsCommand {
public:
    // Prints the list of commands to stdout.
    void printCommands();

    int run();
};

}
