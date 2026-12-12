#pragma once

#include <pvm/core/VmRecord.hpp>
#include <pvm/sbell/SbellClient.hpp>

#include <string>
#include <vector>

namespace pvm {

// The single sbell call shared by every VM-facing command:
//
//   sbell user objects
//     "<params><query>/objects/object/*[type[text()='pvm_vmm_virtual_machine']]</query></params>"
//     "$Token"
//
// Parsing lives here too (parseVms) so each command only formats its own
// view: commands stay independent classes with no duplicated XML logic.
class ObjectsQuery {
public:
    // Brief:
    // Runs the sbell user objects query for VMs and returns the raw response.
    //
    // Algorithm:
    // 1. Builds the XML params string querying for pvm_vmm_virtual_machine objects.
    // 2. Calls client.execute("user", "objects", params).
    // 3. Logs success or failure based on whether the response is successful.
    // 4. Returns the raw XML response.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    //
    // Returns:
    // - The raw XML response string from sbell.
    //
    // Errors:
    // - May throw SessionExpired or BackendFailure from SbellClient::execute().
    //
    // Side Effects:
    // - Sends a query to the external sbell process.
    //
    // Dependencies:
    // - SbellClient::execute(), SbellClient::isSuccess(),
    //   sbell::kBinary, sbell::kModuleUser, sbell::kCmdObjects, sbell::kTypeVm.
    // Runs the query and returns sbell's raw response.
    static std::string fetch(SbellClient& client);

    // Brief:
    // Parses the VM inventory XML response into a list of VmRecord objects.
    //
    // Algorithm:
    // 1. Validates the XML via InventoryXml::read() for "pvm_vmm_obj".
    // 2. Throws BackendFailure if the response was not successful.
    // 3. For each object block:
    //    a. Assigns an incremental 1-based index.
    //    b. Stores the raw block XML.
    //    c. Extracts uuid and name via InventoryXml::identity().
    //    d. Extracts objStatus (first <status> in block).
    //    e. Extracts description, isEnabled.
    //    f. Extracts haEnabled (VM-level, before cluster's).
    //    g. Extracts created and modified datetimes.
    //    h. Extracts OS info from <os> block: type, version, architecture.
    //    i. Extracts machine type from <emulated_machine><type>.
    //    j. Extracts CPU info from <cpu><vcpu>: socket, core, thread.
    //    k. Extracts memory size from first <memory><size>.
    //    l. Extracts localStatus (power state: off/started).
    //    m. Extracts cluster info: clusterStatus, host, qemuVersion.
    //    n. Extracts live usage from <vm_process>: cpuUsage, memUsageBytes.
    //    o. Extracts console info: type, port, bind_address.
    //    p. Counts disks from <disk_manager><disk_list><disk> blocks.
    //    q. Counts NICs from <net_adaptor_list><net_adaptor> blocks.
    // 4. If an inventory sink is attached, publishes the VM records.
    // 5. Returns the list of VmRecord objects.
    //
    // Parameters:
    // - xml: The raw XML response from sbell.
    // - inventory: Optional inventory sink for publishing parsed records (default nullptr).
    //
    // Returns:
    // - A vector of VmRecord objects, numbered in server order.
    //
    // Errors:
    // - Throws BackendFailure when the XML response is not successful.
    // - May throw InventoryParseError on structural corruption.
    //
    // Side Effects:
    // - Updates the inventory sink when available.
    //
    // Dependencies:
    // - InventoryXml::read(), InventoryXml::identity(), Xml::sub(), Xml::text(),
    //   Xml::blocks(), Convert::toInt(), Convert::toLongLong(), Convert::toDouble(),
    //   SbellClient::isSuccess(), VmRecord::vcpu().
    // Flattens every <pvm_vmm_obj> into a VmRecord, numbered in server order.
    // Use SbellClient::isSuccess to tell a good answer from an error
    // payload; error payloads are displayed raw.
    static std::vector<VmRecord> parseVms(const std::string& xml, InventorySink* inventory = nullptr);
};

}
