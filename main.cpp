#include <iostream>
#include <stdexcept>

#include "cli/CliApp.hpp"

using namespace std;

int main(int argc, char* argv[]) {
    try {
        return CliApp().run(argc, argv);
    }
    catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;

        return 1;
    }
}
