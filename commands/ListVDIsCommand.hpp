#pragma once

#include "BaseCommand.hpp"
#include "VdiQuery.hpp"

#include <map>
#include <string>
#include <vector>

using namespace std;

// `vdis` — every desktop family in one numbered table (the same
// numbering `vdi status` / `vdi <action>` use), including the user the
// desktop belongs to and the template it was created from.
class ListVDIsCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    // templateNames maps a template uuid to its display name; ids that
    // are not in the map fall back to the raw uuid.
    static string format(
        const vector<DesktopRecord>& desktops,
        const map<string, string>& templateNames
    );
};