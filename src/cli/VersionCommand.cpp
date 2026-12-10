#include <pvm/cli/VersionCommand.hpp>

#include <iostream>

using namespace std;

namespace pvm {

int VersionCommand::run() {
    cout << "pce " << VERSION << endl;

    return 0;
}

}
