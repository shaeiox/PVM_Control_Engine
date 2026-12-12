#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vm info <number|uuid|name>` — full detail view of a single VM.
//
// The identifier resolves in this order:
//   1. row number from `vms` / `vm status` (interactive use)
//   2. full UUID, or a prefix of at least 8 characters (scripts)
//   3. exact name, then case-insensitive name
// Ambiguous matches throw with the list of candidates instead of guessing.
//
// The same resolve() is reused by the power actions (VMActionCommand).
class VMInfoCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VMInfoCommand with a client and the VM identifier.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores the id string.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - id: The VM identifier (row number, UUID, or name).
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - BaseCommand.
    VMInfoCommand(SbellClient& client, const std::string& id);

    // Brief:
    // Executes `vm info`: fetches VMs, resolves the id, and formats the detail view.
    //
    // Algorithm:
    // 1. Calls ObjectsQuery::fetch(client) to get the raw VM XML.
    // 2. Throws BackendFailure if the response is not successful.
    // 3. Calls ObjectsQuery::parseVms(xml, client.inventory()) to parse the VM records.
    // 4. Calls resolve(vms, id) to find the VM index.
    // 5. Returns formatDetail(vms[index]).
    //
    // Parameters:
    // - None (uses the stored id and client).
    //
    // Returns:
    // - A formatted detail string for the VM.
    //
    // Errors:
    // - Throws BackendFailure when the sbell response is not successful.
    // - Throws std::runtime_error when the identifier does not resolve or is missing.
    // - May throw SessionExpired from SbellClient::execute (via ObjectsQuery::fetch).
    //
    // Side Effects:
    // - Fetches VM inventory from sbell.
    // - Updates the inventory sink when available.
    //
    // Dependencies:
    // - ObjectsQuery::fetch(), ObjectsQuery::parseVms(), SbellClient::isSuccess(),
    //   SbellClient::inventory(), resolve(), formatDetail(), BackendFailure.
    std::string execute() override;

    // Brief:
    // Resolves a VM identifier to an index into the VM records list.
    //
    // Algorithm:
    // 1. Throws a usage error when the id is empty.
    // 2. Builds an Identifiable vector from the VmRecord list.
    // 3. Calls IdentifierResolver::resolve() with noun "VM" and listCommand "vms".
    //
    // Parameters:
    // - vms: The list of VM records.
    // - id: The VM identifier to resolve.
    //
    // Returns:
    // - A zero-based index into the vms vector.
    //
    // Errors:
    // - Throws std::runtime_error when the id is empty or cannot be resolved.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - IdentifierResolver::resolve(), Error::vmInfoUsage(), Error::noVirtualMachines().
    static int resolve(const std::vector<VmRecord>& vms, const std::string& id);

    // Brief:
    // Formats a single VM record into a human-readable detail string.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Builds a string stream with: index, name, UUID, status (local and cluster), host,
    //    enabled, HA, description, created, modified, OS, machine type, vCPU count,
    //    memory, console info.
    // 3. Re-parses vm.raw to list disks (name, media, controller, slot, format, size).
    // 4. Re-parses vm.raw to list NICs (name, device, MAC, vswitch).
    // 5. Appends live CPU and memory usage.
    // 6. Re-parses vm.raw to list object links (cname, crole, oside_name, oside_type).
    //
    // Parameters:
    // - vm: The VmRecord to format.
    //
    // Returns:
    // - A formatted multi-line detail string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs an "output.format" span.
    //
    // Dependencies:
    // - Format::formatBytes(), Convert::toLongLong(), Xml::sub(), Xml::text(),
    //   Xml::blocks(), VmRecord::vcpu(), LogSpan.
    static std::string formatDetail(const VmRecord& vm);

private:
    std::string id;
};

}
