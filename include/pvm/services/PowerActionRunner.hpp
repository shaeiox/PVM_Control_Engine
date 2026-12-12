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
    // Brief:
    // Checks whether a string is one of the supported power actions.
    //
    // Algorithm:
    // 1. Compares the action against start, stop, pause, resume, reset, kill.
    // 2. Returns true on a match, false otherwise.
    //
    // Parameters:
    // - action: The action string to check.
    //
    // Returns:
    // - true when the action is one of the six supported power actions.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // True for the lifecycle actions both command families support.
    static bool isPowerAction(const std::string& action);

    // Brief:
    // Runs the full power-action pipeline: resolve the id, then execute the action.
    //
    // Algorithm:
    // 1. If fetchFailure is non-empty, throws BackendFailure with that payload (the caller's family fetch failed).
    // 2. If the id uses global search (is UUID-shaped), fetches the other object families.
    // 3. If fetching another family fails, throws BackendFailure with the raw failure payload.
    // 4. Resolves the id to a PowerTarget (scoped within own family, or global across families).
    // 5. Calls run() with the resolved target.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    // - own: The command's own object family (VM, Desktop, or Template).
    // - fetchFailure: The raw payload from the caller's failed family fetch, or "" on success.
    // - action: The power action (start/stop/pause/resume/reset/kill).
    // - id: The user-supplied identifier (row number, name, or UUID).
    // - assumeYes: When true, skips confirmation for destructive actions.
    //
    // Returns:
    // - The result message string from run().
    //
    // Errors:
    // - Throws BackendFailure when fetchFailure is non-empty or another family fetch fails.
    // - Throws std::runtime_error when the id cannot be resolved.
    // - May throw SessionExpired from SbellClient::execute when the session has expired.
    // - May throw ActionCancelled when the user declines confirmation.
    //
    // Side Effects:
    // - May fetch additional object families from sbell for global UUID resolution.
    // - May prompt the user for confirmation.
    // - Sends an action request to sbell.
    //
    // Dependencies:
    // - ActionTargetResolver::usesGlobalSearch(), fetchOtherFamilies(), resolve().
    // - SbellClient::execute().
    // - buildParams(), isDestructive(), confirm().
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

    // Brief:
    // Asks for confirmation on destructive actions, runs the action against sbell, and returns the result message.
    //
    // Algorithm:
    // 1. Logs the operation with action, family, target UUID, and confirmation mode.
    // 2. When the action is destructive and assumeYes is false, calls confirm() to prompt the user.
    //    - EOF counts as "no"; scripts must pass --yes.
    //    - If cancelled, rethrows ActionCancelled.
    // 3. Builds sbell params: for "start" includes a full <vm_start> payload; for other actions just <vm_key>.
    // 4. Calls client.execute("vm", action, params).
    // 5. If the response is not successful, throws BackendFailure with a detailed message.
    // 6. Returns a formatted success message with the noun, number, name, and action.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    // - noun: The object type ("VM", "Desktop", or "Template") for prompts and messages.
    // - action: The power action (start/stop/pause/resume/reset/kill).
    // - number: The row number, used in prompts and messages.
    // - name: The object name, used in prompts and messages.
    // - uuid: The resolved UUID from the server (never raw user input).
    // - assumeYes: When true, skips confirmation for destructive actions.
    //
    // Returns:
    // - A success message string like "VM #3 'Oracle' - start request succeeded (VM state not verified)".
    //
    // Errors:
    // - Throws std::runtime_error("Action aborted.") when the user declines confirmation or input is EOF.
    // - Throws BackendFailure with the raw sbell response when the action fails.
    // - May throw SessionExpired from SbellClient::execute when the session has expired.
    //
    // Side Effects:
    // - Prompts the user for confirmation on destructive actions (unless assumeYes).
    // - Sends an action request to the external sbell process.
    //
    // Dependencies:
    // - SbellClient::execute(), SbellClient::isSuccess(), client.prompts().
    // - confirm(), buildParams(), isDestructive().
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
