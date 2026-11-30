#include "VersionCommand.hpp"

#include <iostream>

using namespace std;

int VersionCommand::run() {
    cout << "sbell-client " << VERSION << endl;

    return 0;
}
