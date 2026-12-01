#include "ListCommandsCommand.hpp"

#include <iostream>

using namespace std;

void ListCommandsCommand::printCommands() {
    cout << "Commands:\n"
         << "  login <username>   Login and store the session token\n"
         << "  whoami             Show information about the current user\n"
         << "  vms                List virtual machines (numbered, with UUID)\n"
         << "  vm-status          Power status and resource usage of VMs\n"
         << "  vm-info <id>       Show one VM by number, UUID or name\n"
         << "  cluster            Show cluster / node status\n"
         << "  commands           List available commands\n"
         << "  help               Show help\n"
         << "  version            Show version\n";
}

int ListCommandsCommand::run() {
    printCommands();

    return 0;
}
