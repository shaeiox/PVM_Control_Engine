#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <map>
#include <string>
#include <vector>

namespace pvm {

// `vdi template` — the desktop templates with their hardware shape and
// how many desktops were created from each of them.
class VDITemplateCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    // Brief:
    // Executes `vdi template`: fetches desktop inventory and returns a formatted template table.
    //
    // Algorithm:
    // 1. Calls VdiQuery::fetchInventory(client) to get desktops and templates.
    // 2. Throws BackendFailure if the template list has a failure payload.
    // 3. Builds a map of template uuid -> desktop count from desktop records.
    // 4. Sets countsAvailable to true when the desktop list has no failure.
    // 5. Logs a warning event when desktop counts are unavailable.
    // 6. Returns format(templates.records, desktopCounts, countsAvailable).
    //
    // Parameters:
    // - None (uses the client from BaseCommand).
    //
    // Returns:
    // - A formatted table string listing all templates.
    //
    // Errors:
    // - Throws BackendFailure when the template fetch fails.
    // - May throw SessionExpired from SbellClient::execute (via VdiQuery calls).
    //
    // Side Effects:
    // - Fetches desktop and template inventory from sbell.
    //
    // Dependencies:
    // - VdiQuery::fetchInventory(), BackendFailure, Logger::instance(), format().
    std::string execute() override;

    // Brief:
    // Formats a list of template records into a human-readable table.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Returns "No desktop templates found." when the list is empty.
    // 3. For each template, re-parses d.raw to count disks from <disk_manager><disk_list><disk> blocks.
    // 4. Computes column widths for number, name, OS.
    // 5. Prints a header row and separator row.
    // 6. For each template, prints a row with: number, name, OS type, vCPU count, RAM in MB, disk count,
    //    desktop count (or "-"), status, UUID.
    // 7. Appends a summary line: total template count.
    //
    // Parameters:
    // - templates: The list of template records to format.
    // - desktopCounts: A map from template uuid to the number of desktops created from it.
    // - countsAvailable: Whether desktop counts could be fetched (false means show "-").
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
    // - Format::padLeft(), Format::padRight(), Error::noDesktopTemplates(),
    //   Xml::sub(), Xml::blocks(), DesktopRecord::vcpu(), LogSpan.
    static std::string format(
        const std::vector<DesktopRecord>& templates,
        const std::map<std::string, int>& desktopCounts,
        bool countsAvailable
    );
};

}
