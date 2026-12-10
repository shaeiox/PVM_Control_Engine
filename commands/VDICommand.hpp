#pragma once

#include "BaseCommand.hpp"

#include <string>
#include <vector>

using namespace std;

// `vdi <subcommand>` — the entry point for desktop and template
// management.
//
//   vdi status <id>                          one desktop in detail
//   vdi <id>                                 shorthand for `vdi status <id>`
//   vdi template                             list desktop templates
//   vdi template <id>                        one template in detail
//   vdi template <action> <id> [--yes]       power action on a template
//   vdi start|stop|pause|resume|reset|kill <id> [--yes]
//
// Disambiguation is keyword-first: `vdi <token>` treats the token as an
// id only when it is not one of the keywords above — the same rule
// `vdi template <id>` vs `vdi template <action> <id>` already uses.
//
// Power actions resolve strictly within the desktop list (and template
// actions within the template list) — `vm <action>` keeps resolving
// within the VM list, so a row number always means what the matching
// list view shows. Only a UUID-shaped id crosses families.
//
// 'args' is the full argv-style list: args[0] == "vdi".
class VDICommand : public BaseCommand {
public:
    VDICommand(SbellClient& client, const vector<string>& args);

    string execute() override;

private:
    // Validates the arguments of a desktop power action and runs
    // VDIActionCommand.
    string runPowerAction(const string& action);

    // Validates the arguments of a template power action and runs
    // VDITemplateActionCommand.
    string runTemplatePowerAction();

    vector<string> args;
};
