#include <pvm/cli/ListCommandsCommand.hpp>

#include <iostream>

using namespace std;

namespace pvm {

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
         << "                       <id>                Show one VM (shorthand for 'vm info <id>')\n"
         << "  vdis               List virtual desktops, all families (numbered, with UUID)\n"
         << "  vdi <action>       Manage virtual desktops and templates:\n"
         << "                       status <id>                  Show one desktop by number, UUID or name\n"
         << "                       template                     List desktop templates\n"
         << "                       template <id>                Show one template by number, UUID or name\n"
         << "                       template start <id>          Start a template\n"
         << "                       template stop <id> [--yes]   Stop a template (asks for confirmation)\n"
         << "                       template pause <id>          Pause a running template\n"
         << "                       template resume <id>         Resume a paused template\n"
         << "                       template reset <id> [--yes]  Reset a template (asks for confirmation)\n"
         << "                       template kill <id> [--yes]   Force-kill a template (asks for confirmation)\n"
         << "                       start <id>                   Start a desktop\n"
         << "                       stop <id> [--yes]            Stop a desktop (asks for confirmation)\n"
         << "                       pause <id>                   Pause a running desktop\n"
         << "                       resume <id>                  Resume a paused desktop\n"
         << "                       reset <id> [--yes]           Reset a desktop (asks for confirmation)\n"
         << "                       kill <id> [--yes]            Force-kill a desktop (asks for confirmation)\n"
         << "                       <id>                         Show one desktop (shorthand for 'vdi status <id>')\n"
         << "  Note: power actions resolve UUIDs globally - a uuid from any\n"
         << "        family works with vm/vdi/vdi template start|stop|pause|\n"
         << "        resume|reset|kill. Row numbers and names stay scoped to\n"
         << "        each list; 'info'/'status' views are family-specific.\n"
         << "  cluster            Show cluster / node status\n"
         << "  logs status        Show logging settings, readiness and storage usage\n"
         << "  logs enable|disable  Enable/disable persistent logging (root)\n"
         << "  config show        Show shared logging configuration\n"
         << "  config set <key> <value>  Change logging configuration (root)\n"
         << "  commands           List available commands\n"
         << "  help               Show help\n"
         << "  version            Show version\n";
}

int ListCommandsCommand::run() {
    printCommands();

    return 0;
}

}
