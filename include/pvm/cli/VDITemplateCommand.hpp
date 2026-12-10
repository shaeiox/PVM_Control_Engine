#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <map>
#include <string>
#include <vector>

namespace pvm {

// `vdi template` — the desktop templates with their hardware shape and
// how many desktops were created from each of them.
class VDITemplateCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    std::string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    // desktopCounts maps a template uuid to its desktop count; when
    // countsAvailable is false the counts could not be fetched and the
    // column shows "-".
    static std::string format(
        const std::vector<DesktopRecord>& templates,
        const std::map<std::string, int>& desktopCounts,
        bool countsAvailable
    );
};

}
