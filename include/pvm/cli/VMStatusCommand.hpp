#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vm-status` — compact power/resource view of every VM, still numbered
// and carrying the UUID so it stays usable as an action reference.
class VMStatusCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    std::string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    static std::string format(const std::vector<VmRecord>& vms);
};

}
