#include "ListCommandsCommand.hpp"

#include <iostream>

using namespace std;

void ListCommandsCommand::printCommands() {
    cout << "Commands:\n"
         << "  login <username>   Login and store the session token\n"
         << "  whoami             Show information about the current user\n"
         << "  commands           List available commands\n"
         << "  help               Show help\n"
         << "  version            Show version\n";
}

int ListCommandsCommand::run() {
    printCommands();

    return 0;
}
