#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vdi template start|stop|pause|resume|reset|kill <id> [--yes]` —
// power actions on a single desktop template, executed by the shared
// PowerActionRunner engine (sbell's action endpoint accepts the
// template's own uuid as vm_key, verified).
//
// Row numbers and names resolve within the template list (scoped,
// matching what `vdi template` shows); a UUID-shaped id resolves
// globally across VMs, desktops and templates (ActionTargetResolver).
// Only the UUID that came back from the server is embedded into the
// sbell params; user input never reaches it.
class VDITemplateActionCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VDITemplateActionCommand with a client, action, template identifier, and confirmation flag.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores action, id, and assumeYes.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - action: The power action (start/stop/pause/resume/reset/kill).
    // - id: The template identifier (row number, UUID, or name).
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
    VDITemplateActionCommand(
        SbellClient& client,
        const std::string& action,
        const std::string& id,
        bool assumeYes
    );

    // Brief:
    // Executes a template power action.
    //
    // Algorithm:
    // 1. Calls VdiQuery::fetchTemplates(client) to get template records.
    // 2. Builds a PowerFamily for "Template" with the parsed records.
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
    // - Fetches template inventory from sbell.
    // - Sends a power action request to sbell.
    // - May prompt the user for confirmation.
    //
    // Dependencies:
    // - VdiQuery::fetchTemplates(), PowerActionRunner::execute(), BackendFailure.
    std::string execute() override;

private:
    std::string action;
    std::string id;
    bool assumeYes;
};

}
