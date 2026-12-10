#include <pvm/cli/Application.hpp>
#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    try { return pvm::runApplication(argc, argv); }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
