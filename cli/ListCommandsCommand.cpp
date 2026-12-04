#include "ListCommandsCommand.hpp"

#include <iostream>

using namespace std;

void ListCommandsCommand::printCommands() {
    cout << "Commands:\n"
         << "  login <username>   Login and store the session token\n"
         << "  whoami             Show information about the current user\n"
         << "  vms                List virtual machines (numbered, with UUID)\n"
         << "  vm <action>        Manage virtual machines:\n"
         << "                       status              Power status and resource usage of VMs\n"
         << "                       info <id>           Show one VM by number, UUID or name\n"
         << "                       start <id>          Start a VM\n"
         << "                       stop <id> [--yes]   Stop a VM (asks for confirmation)\n"
         << "                       pause <id>          Pause a running VM\n"
         << "                       resume <id>         Resume a paused VM\n"
         << "                       reset <id> [--yes]  Reset a VM (asks for confirmation)\n"
         << "                       kill <id> [--yes]   Force-kill a VM (asks for confirmation)\n"
         << "  vdis               List virtual desktops, all families (numbered, with UUID)\n"
         << "  vdi <action>       Manage virtual desktops and templates:\n"
         << "                       status <id>          Show one desktop by number, UUID or name\n"
         << "                       template             List desktop templates\n"
         << "                       start <id>           Start a desktop\n"
         << "                       stop <id> [--yes]    Stop a desktop (asks for confirmation)\n"
         << "                       pause <id>           Pause a running desktop\n"
         << "                       resume <id>          Resume a paused desktop\n"
         << "                       reset <id> [--yes]   Reset a desktop (asks for confirmation)\n"
         << "                       kill <id> [--yes]    Force-kill a desktop (asks for confirmation)\n"
         << "  cluster            Show cluster / node status\n"
         << "  commands           List available commands\n"
         << "  help               Show help\n"
         << "  version            Show version\n";
}

int ListCommandsCommand::run() {
    printCommands();

    return 0;
}