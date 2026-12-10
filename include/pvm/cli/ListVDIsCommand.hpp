#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <map>
#include <string>
#include <vector>

namespace pvm {

// `vdis` — every desktop family in one numbered table (the same
// numbering `vdi status` / `vdi <action>` use), including the user the
// desktop belongs to and the template it was created from.
class ListVDIsCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    std::string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    // templateNames maps a template uuid to its display name; ids that
    // are not in the map fall back to the raw uuid.
    static std::string format(
        const std::vector<DesktopRecord>& desktops,
        const std::map<std::string, std::string>& templateNames
    );
};

}
