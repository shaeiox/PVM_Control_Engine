#include "HelpCommand.hpp"

#include "ListCommandsCommand.hpp"

#include <iostream>

using namespace std;

int HelpCommand::run() {
    cout << "sbell-client - command line interface for sbell\n"
         << "\n"
         << "Usage:\n"
         << "  sbell-client <command> [arguments]\n"
         << "\n";

    ListCommandsCommand().printCommands();

    cout << "\n"
         << "Options:\n"
         << "  -h, --help         Same as 'help'\n"
         << "  -V, --version      Same as 'version'\n"
         << "\n"
         << "Examples:\n"
         << "  sbell-client login admin\n"
         << "  sbell-client whoami\n"
         << "  sbell-client vms\n"
         << "  sbell-client vm status\n"
         << "  sbell-client vm info 18\n"
         << "  sbell-client vm info Oracle\n"
<<<<<<< HEAD
         << "  sbell-client vm start 3\n"
         << "  sbell-client vm stop 3 --yes\n"
=======
         << "  sbell-client vm Oracle\n"
         << "  sbell-client vm start 3\n"
         << "  sbell-client vm stop 3 --yes\n"
         << "  sbell-client vdis\n"
         << "  sbell-client vdi status 1\n"
         << "  sbell-client vdi 2\n"
         << "  sbell-client vdi template\n"
         << "  sbell-client vdi template Win10\n"
         << "  sbell-client vdi template stop 1 --yes\n"
         << "  sbell-client vdi stop 2 --yes\n"
         << "  sbell-client vm stop 11111111-2222-3333-4444-555555555555\n"
>>>>>>> arena/bc9d2222-pvm-control-engine
         << "  sbell-client cluster\n";

    return 0;
}

void HelpCommand::printUsage() {
    cerr << "Usage: sbell-client <command> [arguments]" << endl;
    cerr << "Run 'sbell-client help' for more information." << endl;
}
