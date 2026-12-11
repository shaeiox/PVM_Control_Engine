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
    // Runs the query and returns sbell's raw response.
    static std::string fetch(SbellClient& client);

    // Flattens every <pvm_vmm_obj> into a VmRecord, numbered in server order.
    // Use SbellClient::isSuccess to tell a good answer from an error
    // payload; error payloads are displayed raw.
    static std::vector<VmRecord> parseVms(const std::string& xml, InventorySink* inventory = nullptr);
};

}
