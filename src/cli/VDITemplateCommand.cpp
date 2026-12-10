#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/VDITemplateCommand.hpp>

#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>

#include <map>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

string VDITemplateCommand::execute() {
    auto inventory = VdiQuery::fetchInventory(client);
    const auto& templates = inventory.templates;

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!templates.failureRaw.empty()) {
        throw BackendFailure(templates.failureRaw);
    }

    // Best effort: a failed desktop listing must not break the template
    // table, the DESKTOPS column just shows "-".
    map<string, int> desktopCounts;
    bool countsAvailable = false;

    const auto& desktops = inventory.desktops;

    if (desktops.failureRaw.empty()) {
        countsAvailable = true;

        for (const DesktopRecord& d : desktops.records) {
            if (!d.templateUuid.empty()) {
                ++desktopCounts[d.templateUuid];
            }
        }
    }

    if (!countsAvailable) Logger::instance().event(LogLevel::Warn, "inventory.desktop_counts_unavailable");

    return format(templates.records, desktopCounts, countsAvailable);
}

string VDITemplateCommand::format(
    const vector<DesktopRecord>& templates,
    const map<string, int>& desktopCounts,
    bool countsAvailable
) {
    LogSpan formatting("output.format", LogLevel::Debug);
    if (templates.empty()) {
        return "No desktop templates found.";
    }

    // Disk count per template, straight from the raw XML.
    vector<int> diskCounts;

    for (const DesktopRecord& d : templates) {
        const string hardware = Xml::sub(
            Xml::sub(d.raw, "virtual_machine"),
            "hardware"
        );

        const string diskList = Xml::sub(
            Xml::sub(hardware, "disk_manager"),
            "disk_list"
        );

        diskCounts.push_back(
            (int) Xml::blocks(diskList, "<disk>", "</disk>").size()
        );
    }

    size_t numWidth = to_string(templates.size()).size();
    size_t nameWidth = 4;     // "NAME"
    size_t osWidth = 2;       // "OS"

    for (const DesktopRecord& d : templates) {
        nameWidth = max(nameWidth, d.name.size());
        osWidth = max(osWidth, d.osType.size());
    }

    string out;

    out += Format::padLeft("#", numWidth) + "  "
        + Format::padRight("NAME", nameWidth) + "  "
        + Format::padRight("OS", osWidth) + "  "
        + Format::padLeft("vCPU", 4) + "  "
        + Format::padLeft("RAM(MB)", 7) + "  "
        + Format::padLeft("DISKS", 5) + "  "
        + Format::padLeft("DESKTOPS", 8) + "  "
        + Format::padRight("STATUS", 6) + "  "
        + "UUID";

    out += "\n";

    out += string(numWidth, '-') + "  "
        + string(nameWidth, '-') + "  "
        + string(osWidth, '-') + "  "
        + string(4, '-') + "  "
        + string(7, '-') + "  "
        + string(5, '-') + "  "
        + string(8, '-') + "  "
        + string(6, '-') + "  "
        + string(36, '-');

    out += "\n";

    for (size_t i = 0; i < templates.size(); ++i) {
        const DesktopRecord& d = templates[i];

        auto count = desktopCounts.find(d.uuid);

        string desktops = countsAvailable
            ? to_string(
                count == desktopCounts.end() ? 0 : count->second
            )
            : string("-");

        out += Format::padLeft(to_string(d.index), numWidth) + "  "
            + Format::padRight(d.name, nameWidth) + "  "
            + Format::padRight(d.osType, osWidth) + "  "
            + Format::padLeft(to_string(d.vcpu()), 4) + "  "
            + Format::padLeft(to_string(d.memoryMb), 7) + "  "
            + Format::padLeft(to_string(diskCounts[i]), 5) + "  "
            + Format::padLeft(desktops, 8) + "  "
            + Format::padRight(
                d.localStatus.empty() ? "-" : d.localStatus,
                6
            ) + "  "
            + d.uuid;

        out += "\n";
    }

    out += "\nTotal: " + to_string(templates.size()) + " template(s)";

    return out;
}

}
