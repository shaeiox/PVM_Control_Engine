#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vdi template status <number|uuid|name>` — full detail view of a
// single desktop template. The identifier resolves within the template
// list (the same numbering `vdi template` shows). The rendering is
// shared with `vdi status` — a template simply has no owner/zone lines.
class VDITemplateStatusCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VDITemplateStatusCommand with a client and the template identifier.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores the id string.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - id: The template identifier (row number, UUID, or name).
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
    VDITemplateStatusCommand(SbellClient& client, const std::string& id);

    // Brief:
    // Executes `vdi template status`: fetches templates, resolves the id, and formats the detail view.
    //
    // Algorithm:
    // 1. Calls VdiQuery::fetchTemplates(client) to get template records.
    // 2. Throws BackendFailure if the template list has a failure payload.
    // 3. Builds an Identifiable vector from the template records.
    // 4. Calls IdentifierResolver::resolve() with noun "Template" and listCommand "vdi template".
    // 5. Returns VDIStatusCommand::formatDetail(list.records[index], "").
    //
    // Parameters:
    // - None (uses the stored id and client).
    //
    // Returns:
    // - A formatted detail string for the template.
    //
    // Errors:
    // - Throws BackendFailure when the template fetch fails.
    // - Throws std::runtime_error when the identifier cannot be resolved.
    // - May throw SessionExpired from SbellClient::execute (via VdiQuery::fetchTemplates).
    //
    // Side Effects:
    // - Fetches template inventory from sbell.
    //
    // Dependencies:
    // - VdiQuery::fetchTemplates(), IdentifierResolver::resolve(),
    //   VDIStatusCommand::formatDetail(), BackendFailure,
    //   Error::noDesktopTemplates().
    std::string execute() override;

private:
    std::string id;
};

}
