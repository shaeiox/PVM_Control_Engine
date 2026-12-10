#include <pvm/cli/VersionCommand.hpp>

#include <iostream>

using namespace std;

namespace pvm {

int VersionCommand::run() {
    cout << "sbell-client " << VERSION << endl;

    return 0;
}

}
