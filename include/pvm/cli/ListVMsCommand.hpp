#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vms` — numbered list of every pvm_vmm_virtual_machine, with UUID so a
// row can be referenced later by `vm-info` and the future action commands
// (vm-start / vm-stop / ...). The number is only stable within one run;
// scripts should prefer the UUID.
class ListVMsCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    std::string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    static std::string format(const std::vector<VmRecord>& vms);
};

}
