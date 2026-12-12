#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vm pause|resume|reset|kill|stop|start <id> [--yes]` — power actions
// on a single VM, executed by the shared PowerActionRunner engine.
//
// Row numbers and names resolve within the VM list (scoped, matching
// what `vms` shows); a UUID-shaped id resolves globally across VMs,
// desktops and templates (ActionTargetResolver), so
// `vm stop <desktop-uuid>` works — and the reverse via `vdi <action>`.
// Only the UUID that came back from the server is embedded into the
// sbell params; user input never reaches it.
class VMActionCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VMActionCommand with a client, action, VM identifier, and confirmation flag.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores action, id, and assumeYes.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - action: The power action (start/stop/pause/resume/reset/kill).
    // - id: The VM identifier (row number, UUID, or name).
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
    VMActionCommand(
        SbellClient& client,
        const std::string& action,
        const std::string& id,
        bool assumeYes
    );

    // Brief:
    // Executes a VM power action.
    //
    // Algorithm:
    // 1. Calls ObjectsQuery::fetch(client) to get the VM inventory XML.
    // 2. Determines if the response was successful.
    // 3. Builds a PowerFamily for "VM" with the parsed VM records (or empty on failure).
    // 4. Calls PowerActionRunner::execute() with the own family, the raw XML as fetchFailure on failure,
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
    // - Fetches VM inventory from sbell.
    // - Sends a power action request to sbell.
    // - May prompt the user for confirmation.
    //
    // Dependencies:
    // - ObjectsQuery::fetch(), ObjectsQuery::parseVms(), SbellClient::isSuccess(),
    //   SbellClient::inventory(), PowerActionRunner::execute(), BackendFailure.
    std::string execute() override;

private:
    std::string action;
    std::string id;
    bool assumeYes;
};

}
