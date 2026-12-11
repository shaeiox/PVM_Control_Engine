#include <pvm/cli/HelpCommand.hpp>

#include <pvm/cli/ListCommandsCommand.hpp>

#include <iostream>

using namespace std;

namespace pvm {

int HelpCommand::run() {
    cout << "pvm_control_engine - command line interface for sbell\n"
         << "\n"
         << "Usage:\n"
         << "  pce                       Interactive shell (TTY only)\n"
         << "  pce shell                 Explicit interactive shell\n"
         << "  pce <command> [arguments]  One-shot/script mode\n"
         << "\n";

    ListCommandsCommand().printCommands();

    cout << "\n"
         << "Options:\n"
         << "  --query-concurrency <1..6>  Max parallel inventory queries (default 3; 1 = serial)\n"
         << "  --debug           Detailed timings for this invocation (prefix before command)\n"
         << "  --no-log          Disable logs for this invocation (prefix before command)\n"
         << "  -h, --help         Same as 'help'\n"
         << "  -V, --version      Same as 'version'\n"
         << "\n"
         << "Examples:\n"
         << "  pce login admin\n"
         << "  pce vms\n"
         << "  pce vm status\n"
         << "  pce vm info 18\n"
         << "  pce vm info Oracle\n"
         << "  pce vm Oracle\n"
         << "  pce vm start 3\n"
         << "  pce vm stop 3 --yes\n"
         << "  pce vdis\n"
         << "  pce vdi status 1\n"
         << "  pce vdi 2\n"
         << "  pce vdi template\n"
         << "  pce vdi template Win10\n"
         << "  pce vdi template stop 1 --yes\n"
         << "  pce vdi stop 2 --yes\n"
         << "  pce vm stop <UUID>\n"
         << "  pce cluster\n";

    return 0;
}

void HelpCommand::printUsage() {
    cerr << "Usage: pce <command> [arguments]" << endl;
    cerr << "Run 'pce help' for more information." << endl;
}

}
