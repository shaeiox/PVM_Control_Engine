#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <string>

namespace pvm {

// `vdi status <number|uuid|name>` — full detail view of a single desktop.
//
// The identifier resolves within the merged desktop list (the same
// numbering `vdis` shows): row number, full UUID or a prefix of at least
// 8 characters, exact name, then case-insensitive name — the shared
// IdentifierResolver used by the VM commands.
class VDIStatusCommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VDIStatusCommand with a client and the desktop identifier.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores the id string.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - id: The desktop identifier (row number, UUID, or name).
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
    VDIStatusCommand(SbellClient& client, const std::string& id);

    // Brief:
    // Executes `vdi status`: fetches desktops, resolves the id, and formats the detail view.
    //
    // Algorithm:
    // 1. Calls VdiQuery::fetchAllDesktops(client) to get all desktop records.
    // 2. Throws BackendFailure if the desktop list has a failure payload.
    // 3. Builds an Identifiable vector from the desktop records.
    // 4. Calls IdentifierResolver::resolve() with noun "Desktop" and listCommand "vdis".
    // 5. Fetches templates via VdiQuery::fetchTemplates() to look up the template name.
    // 6. Returns formatDetail(d, templateName).
    //
    // Parameters:
    // - None (uses the stored id and client).
    //
    // Returns:
    // - A formatted detail string for the desktop.
    //
    // Errors:
    // - Throws BackendFailure when the desktop fetch fails.
    // - Throws std::runtime_error when the identifier cannot be resolved.
    // - May throw SessionExpired from SbellClient::execute (via VdiQuery calls).
    //
    // Side Effects:
    // - Fetches desktop and template inventory from sbell.
    //
    // Dependencies:
    // - VdiQuery::fetchAllDesktops(), VdiQuery::fetchTemplates(),
    //   IdentifierResolver::resolve(), formatDetail(), BackendFailure,
    //   Error::noVirtualDesktops().
    std::string execute() override;

    // Brief:
    // Formats a single DesktopRecord into a human-readable detail string.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Determines if the record is a template (by comparing type to templateType()).
    // 3. Prints header: Template/Desktop #index, name.
    // 4. Prints type, UUID, status (local and cluster), host.
    // 5. Prints enabled and HA.
    // 6. For non-templates: prints computer name, user, zone, and template.
    // 7. Prints description (if non-empty), created, modified, create mode, LDAP joined.
    // 8. Prints OS, machine type, vCPU count, memory.
    // 9. Re-parses d.raw to list disks (name, media, controller, slot, format, size).
    // 10. Re-parses d.raw to list NICs (name, device, MAC, vswitch, tap).
    // 11. Prints console info (type, port, bind, password enable, broker active) — passwords are shown if present in the record but were never parsed from XML.
    // 12. Prints cluster info (host, auto start, always on, active task, qemu version).
    // 13. Prints live CPU and memory usage.
    // 14. Prints runtime attachments (if any).
    // 15. For non-templates: prints policy (timeout, limits) and usage (download, upload, use time).
    // 16. Prints quota and version key (if present).
    //
    // Parameters:
    // - d: The DesktopRecord to format.
    // - templateName: The resolved template name (may be empty).
    //
    // Returns:
    // - A formatted multi-line detail string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs an "output.format" span.
    //
    // Dependencies:
    // - VdiQuery::templateType(), Xml::sub(), Xml::text(), Xml::blocks(),
    //   Convert::toLongLong(), Format::formatBytes(), LogSpan,
    //   DesktopRecord::vcpu().
    static std::string formatDetail(
        const DesktopRecord& d,
        const std::string& templateName
    );

private:
    std::string id;
};

}
