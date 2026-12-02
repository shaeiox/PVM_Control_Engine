#pragma once

#include "BaseCommand.hpp"

#include <string>
#include <vector>

using namespace std;

// `vm <action> ...` — the single entry point for VM management.
//
//   vm status                           power/resource table (old vm-status)
//   vm info <id>                        one VM in detail (old vm-info)
//   vm start|stop|pause|resume|reset|kill <id> [--yes]
//
// The old `vm-status` / `vm-info` names keep working as hidden aliases,
// expanded by CommandAliases before this command is reached.
//
// 'args' is the full argv-style list: args[0] == "vm".
class VMCommand : public BaseCommand {
public:
    VMCommand(SbellClient& client, const vector<string>& args);

    string execute() override;

private:
    // Validates the arguments of a power action and runs VMActionCommand.
    string runPowerAction(const string& action);

    vector<string> args;
};
