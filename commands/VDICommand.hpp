#pragma once

#include "BaseCommand.hpp"

#include <string>
#include <vector>

using namespace std;

// `vdi <subcommand>` — the entry point for desktop and template
// management.
//
//   vdi status <id>                          one desktop in detail
//   vdi template                             list desktop templates
//   vdi start|stop|pause|resume|reset|kill <id> [--yes]
//
// Power actions live here too, but resolve strictly within the desktop
// list — `vm <action>` keeps resolving within the VM list, so a row
// number always means what the matching list view shows.
//
// 'args' is the full argv-style list: args[0] == "vdi".
class VDICommand : public BaseCommand {
public:
    VDICommand(SbellClient& client, const vector<string>& args);

    string execute() override;

private:
    // Validates the arguments of a power action and runs
    // VDIActionCommand.
    string runPowerAction(const string& action);

    vector<string> args;
};