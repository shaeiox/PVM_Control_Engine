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

    // Brief:
    // Executes `vms`: fetches VMs and returns a formatted table.
    //
    // Algorithm:
    // 1. Calls ObjectsQuery::fetch(client) to get the raw VM XML.
    // 2. Throws BackendFailure if the response is not successful.
    // 3. Calls ObjectsQuery::parseVms(xml, client.inventory()) to parse the VM records.
    // 4. Returns format(vms).
    //
    // Parameters:
    // - None (uses the client from BaseCommand).
    //
    // Returns:
    // - A formatted table string listing all VMs.
    //
    // Errors:
    // - Throws BackendFailure when the sbell response is not successful.
    // - May throw SessionExpired from SbellClient::execute (via ObjectsQuery::fetch).
    //
    // Side Effects:
    // - Fetches VM inventory from sbell.
    // - Updates the inventory sink when available.
    //
    // Dependencies:
    // - ObjectsQuery::fetch(), ObjectsQuery::parseVms(), SbellClient::isSuccess(),
    //   SbellClient::inventory(), format(), BackendFailure.
    std::string execute() override;

    // Brief:
    // Formats a list of VmRecord objects into a human-readable table.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Returns "No virtual machines found." when the list is empty.
    // 3. Computes column widths for number, name, status, vCPU, RAM, OS.
    // 4. Prints a header row and separator row.
    // 5. For each VM, prints a row with: number, name, status, vCPU count, RAM in MB, OS type, UUID.
    // 6. Counts started and off VMs.
    // 7. Appends a summary line: total, started, off counts.
    //
    // Parameters:
    // - vms: The list of VM records to format.
    //
    // Returns:
    // - A formatted table string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs an "output.format" span.
    //
    // Dependencies:
    // - Format::padLeft(), Format::padRight(), Error::noVirtualMachines(),
    //   VmRecord::vcpu(), LogSpan.
    static std::string format(const std::vector<VmRecord>& vms);
};

}
