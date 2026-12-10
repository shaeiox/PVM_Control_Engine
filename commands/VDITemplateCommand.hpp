#pragma once

#include "BaseCommand.hpp"
#include "VdiQuery.hpp"

#include <map>
#include <string>
#include <vector>

using namespace std;

// `vdi template` — the desktop templates with their hardware shape and
// how many desktops were created from each of them.
class VDITemplateCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    // desktopCounts maps a template uuid to its desktop count; when
    // countsAvailable is false the counts could not be fetched and the
    // column shows "-".
    static string format(
        const vector<DesktopRecord>& templates,
        const map<string, int>& desktopCounts,
        bool countsAvailable
    );
};