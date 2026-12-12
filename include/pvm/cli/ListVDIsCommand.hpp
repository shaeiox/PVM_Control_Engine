#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <map>
#include <string>
#include <vector>

namespace pvm {

// `vdis` — every desktop family in one numbered table (the same
// numbering `vdi status` / `vdi <action>` use), including the user the
// desktop belongs to and the template it was created from.
class ListVDIsCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    // Brief:
    // Executes `vdis`: fetches desktop inventory and returns a formatted table.
    //
    // Algorithm:
    // 1. Calls VdiQuery::fetchInventory(client) to get desktops and templates.
    // 2. Throws BackendFailure if the desktop list has a failure payload.
    // 3. Builds a map of template uuid -> template name from the template records.
    // 4. Logs a warning event when template names are unavailable.
    // 5. Returns format(desktops.records, templateNames).
    //
    // Parameters:
    // - None (uses the client from BaseCommand).
    //
    // Returns:
    // - A formatted table string listing all desktops.
    //
    // Errors:
    // - Throws BackendFailure when the desktop fetch fails.
    // - May throw SessionExpired from SbellClient::execute (via VdiQuery calls).
    //
    // Side Effects:
    // - Fetches desktop and template inventory from sbell.
    //
    // Dependencies:
    // - VdiQuery::fetchInventory(), BackendFailure, Logger::instance(), format().
    std::string execute() override;

    // Brief:
    // Formats a list of desktop records into a human-readable table.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Returns "No virtual desktops found." when the list is empty.
    // 3. For each desktop, computes a template label (name, uuid, or "-").
    // 4. Counts started and off desktops.
    // 5. Computes column widths for number, name, type, status, user, template, OS.
    // 6. Prints a header row and separator row.
    // 7. For each desktop, prints a row with: number, name, short type, status, user, template, OS, vCPU, RAM, host, UUID.
    // 8. Appends a summary line: total, started, off counts.
    //
    // Parameters:
    // - desktops: The list of desktop records to format.
    // - templateNames: A map from template uuid to template display name.
    //
    // Returns:
    // - A formatted table string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs an "output.format" span.
    //
    // Dependencies:
    // - Format::padLeft(), Format::padRight(), Error::noVirtualDesktops(),
    //   shortType(), templateLabel(), DesktopRecord::vcpu(), LogSpan.
    static std::string format(
        const std::vector<DesktopRecord>& desktops,
        const std::map<std::string, std::string>& templateNames
    );
};

}
