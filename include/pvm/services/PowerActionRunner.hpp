#pragma once

#include <pvm/services/ActionTarget.hpp>
#include <pvm/sbell/SbellClient.hpp>

#include <string>

namespace pvm {

// The single power-action engine behind `vm <action>` and `vdi <action>`.
//
// sbell exposes one action endpoint for both object families:
//
//   sbell vm <action> "<vm_key>UUID</vm_key>" "$Token"
//
// and a desktop's or template's own uuid is a valid vm_key, so the whole
// pipeline (confirmation, params XML, response checking, result message)
// lives here once. 'noun' ("VM" / "Desktop" / "Template") only shapes the
// prompt and the messages.
class PowerActionRunner {
public:
    // True for the lifecycle actions both command families support.
    static bool isPowerAction(const std::string& action);

    // The full pipeline every power-action command shares: resolve 'id'
    // against 'own' (a UUID-shaped id may name an object in any family —
    // see ActionTargetResolver), then run() on the resolved target.
    //
    // 'fetchFailure' is the raw payload when the command's own family
    // fetch failed; it is returned untouched so the user sees exactly
    // what sbell said. Pass "" after a successful fetch.
    static std::string execute(
        SbellClient& client,
        const PowerFamily& own,
        const std::string& fetchFailure,
        const std::string& action,
        const std::string& id,
        bool assumeYes
    );

    // Asks for confirmation when the action is destructive (kill/reset/
    // stop) and 'assumeYes' is false, runs the action against 'uuid' and
    // returns the result message.
    //
    // Throws runtime_error("Action aborted.") at the prompt (EOF counts
    // as "no", so scripts must pass --yes), and runtime_error with the
    // raw sbell response when the action fails. An expired session
    // surfaces as SessionExpired from SbellClient::execute.
    static std::string run(
        SbellClient& client,
        const std::string& noun,     // "VM" / "Desktop" / "Template"
        const std::string& action,   // start/stop/pause/resume/reset/kill
        int number,             // row number, for prompt/messages
        const std::string& name,
        const std::string& uuid,     // resolved from the server, never user input
        bool assumeYes
    );
};

}
