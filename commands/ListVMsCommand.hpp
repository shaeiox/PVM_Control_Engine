#pragma once

#include "BaseCommand.hpp"
#include "ObjectsQuery.hpp"

#include <string>
#include <vector>

using namespace std;

// `vms` — numbered list of every pvm_vmm_virtual_machine, with UUID so a
// row can be referenced later by `vm-info` and the future action commands
// (vm-start / vm-stop / ...). The number is only stable within one run;
// scripts should prefer the UUID.
class ListVMsCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    static string format(const vector<VmRecord>& vms);
};
