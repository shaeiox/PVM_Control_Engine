#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vdi start|stop|pause|resume|reset|kill <id> [--yes]` — power actions
// on a single desktop, executed by the shared PowerActionRunner engine
// (sbell's action endpoint accepts the desktop's own uuid as vm_key).
//
// Row numbers and names resolve within the desktop list (scoped,
// matching what `vdis` shows); a UUID-shaped id resolves globally
// across VMs, desktops and templates (ActionTargetResolver), so
// `vdi stop <vm-uuid>` works too. Only the UUID that came back from
// the server is embedded into the sbell params; user input never
// reaches it.
class VDIActionCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VDIActionCommand with a client, action, desktop identifier, and confirmation flag.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores action, id, and assumeYes.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - action: The power action (start/stop/pause/resume/reset/kill).
    // - id: The desktop identifier (row number, UUID, or name).
    // - assumeYes: When true, skips confirmation for destructive actions.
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
    VDIActionCommand(
        SbellClient& client,
        const std::string& action,
        const std::string& id,
        bool assumeYes
    );

    // Brief:
    // Executes a desktop power action.
    //
    // Algorithm:
    // 1. Calls VdiQuery::fetchAllDesktops(client) to get all desktop records.
    // 2. Builds a PowerFamily for "Desktop" with the parsed records.
    // 3. Calls PowerActionRunner::execute() with the own family, the failureRaw payload,
    //    the action, the id, and assumeYes.
    //
    // Parameters:
    // - None (uses the stored action, id, assumeYes, and client).
    //
    // Returns:
    // - The result message string from PowerActionRunner.
    //
    // Errors:
    // - May throw BackendFailure with the raw sbell response when the fetch or action fails.
    // - May throw SessionExpired from SbellClient::execute (via PowerActionRunner).
    // - May throw ActionCancelled when the user declines confirmation.
    // - May throw std::runtime_error when the id cannot be resolved.
    //
    // Side Effects:
    // - Fetches desktop inventory from sbell.
    // - Sends a power action request to sbell.
    // - May prompt the user for confirmation.
    //
    // Dependencies:
    // - VdiQuery::fetchAllDesktops(), PowerActionRunner::execute(), BackendFailure.
    std::string execute() override;

private:
    std::string action;
    std::string id;
    bool assumeYes;
};

}
