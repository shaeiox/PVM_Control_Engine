#include <pvm/cli/CliApp.hpp>

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        return pvm::CliApp().run(argc, argv);
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;

        return 1;
    }
}
