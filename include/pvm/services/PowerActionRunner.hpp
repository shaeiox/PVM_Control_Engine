#pragma once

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
// lives here once. Each command resolves its identifier within its own
// list (or, for a UUID-shaped id, globally across families — see
// ActionTargetResolver) and hands the target over; 'noun' ("VM" /
// "Desktop" / "Template") only shapes the prompt and the messages.
class PowerActionRunner {
public:
    // True for the lifecycle actions both command families support.
    static bool isPowerAction(const std::string& action);

    // Asks for confirmation when the action is destructive (kill/reset/
    // stop) and 'assumeYes' is false, runs the action against 'uuid' and
    // returns the result message.
    //
    // Throws std::runtime_error("Action aborted.") at the prompt (EOF counts
    // as "no", so scripts must pass --yes), and std::runtime_error with the
    // raw sbell response when the action fails. An UnAuthorized response
    // is returned untouched so CliApp can show its login hint.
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
