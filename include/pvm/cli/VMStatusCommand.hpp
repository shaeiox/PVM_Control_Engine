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

    // Brief:
    // Executes `vm-status`: fetches VMs and returns a compact status table.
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
    // - A formatted compact status table string.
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
    // Formats a list of VmRecord objects into a compact status table.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Returns "No virtual machines found." when the list is empty.
    // 3. Computes column widths for number, name, status, host.
    // 4. Prints a header row and separator row.
    // 5. For each VM, prints a row with: number, name, status, host, CPU usage %, memory in MiB, UUID.
    // 6. Counts started VMs.
    // 7. Appends a summary line: running count, total count.
    //
    // Parameters:
    // - vms: The list of VM records to format.
    //
    // Returns:
    // - A formatted compact status table string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs an "output.format" span.
    //
    // Dependencies:
    // - Format::padLeft(), Format::padRight(), Error::noVirtualMachines(),
    //   LogSpan, std::ostringstream, std::fixed, std::setprecision.
    static std::string format(const std::vector<VmRecord>& vms);
};

}
