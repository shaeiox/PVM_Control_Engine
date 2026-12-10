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

    // True when the response carries <status>success</status>.
    // UnAuthorized and error answers are NOT successes: commands pass such
    // responses through untouched so CliApp can show its login hint.
    static bool isSuccess(const std::string& xml);

    // Flattens every <pvm_vmm_obj> into a VmRecord, numbered in server order.
    static std::vector<VmRecord> parseVms(const std::string& xml);
};

}
