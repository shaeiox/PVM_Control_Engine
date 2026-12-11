#include <pvm/cli/ListCommandsCommand.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <iostream>
namespace pvm {
void ListCommandsCommand::printCommands() { std::cout << CommandCatalog::help(); }
int ListCommandsCommand::run() { printCommands(); return 0; }
}
