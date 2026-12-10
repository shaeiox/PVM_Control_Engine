#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vm <action> ...` — the single entry point for VM management.
//
//   vm status                           power/resource table (old vm-status)
//   vm info <id>                        one VM in detail (old vm-info)
//   vm start|stop|pause|resume|reset|kill <id> [--yes]
//   vm <id>                             shorthand for `vm info <id>`
//
// Disambiguation is keyword-first: `vm <token>` treats the token as an
// id only when it is not one of the keywords above — the same rule
// `vdi template <id>` vs `vdi template <action> <id>` already uses.
//
// The old `vm-status` / `vm-info` names keep working as hidden aliases,
// expanded by CommandAliases before this command is reached.
//
// 'args' is the full argv-style list: args[0] == "vm".
class VMCommand : public BaseCommand {
public:
    VMCommand(SbellClient& client, const std::vector<std::string>& args);

    std::string execute() override;

private:
    // Validates the arguments of a power action and runs VMActionCommand.
    std::string runPowerAction(const std::string& action);

    std::vector<std::string> args;
};

}
