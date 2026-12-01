#pragma once

#include "BaseCommand.hpp"
#include "ObjectsQuery.hpp"

#include <string>
#include <vector>

using namespace std;

// `vm-status` — compact power/resource view of every VM, still numbered
// and carrying the UUID so it stays usable as an action reference.
class VMStatusCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    static string format(const vector<VmRecord>& vms);
};
