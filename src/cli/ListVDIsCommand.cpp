#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/ListVDIsCommand.hpp>

#include <pvm/core/Format.hpp>

#include <map>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

namespace {

// "pvm_desktop_lite_virtual_desktop" -> "lite",
// "pvm_desktop_template" -> "template". Unknown shapes pass through.
string shortType(const string& type) {
    const string prefix = "pvm_desktop_";
    const string suffix = "_virtual_desktop";

    string out = type;

    if (out.rfind(prefix, 0) == 0) {
        out = out.substr(prefix.size());
    }

    if (
        out.size() > suffix.size()
        && out.rfind(suffix) == out.size() - suffix.size()
    ) {
        out = out.substr(0, out.size() - suffix.size());
    }

    // Default desktop is treated as clone
    if (out.empty() || out == "virtual_desktop") {
        return "clone";
    }

    return out;
}

// Resolved TEMPLATE cell for one desktop: the template name when known,
// the raw uuid when the template is missing from the list, "-" otherwise.
string templateLabel(
    const DesktopRecord& d,
    const map<string, string>& templateNames
) {
    auto found = templateNames.find(d.templateUuid);

    if (found != templateNames.end()) {
        return found->second;
    }

    return d.templateUuid.empty() ? string("-") : d.templateUuid;
}

}

string ListVDIsCommand::execute() {
    auto inventory = VdiQuery::fetchInventory(client);
    const auto& desktops = inventory.desktops;

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!desktops.failureRaw.empty()) {
        throw BackendFailure(desktops.failureRaw);
    }

    // Template names for the TEMPLATE column. A failed template query
    // must not break the listing, so unresolved ids fall back to the
    // raw uuid.
    map<string, string> templateNames;

    const auto& templates = inventory.templates;
    if (!templates.failureRaw.empty())
        Logger::instance().event(LogLevel::Warn, "inventory.template_names_unavailable");

    for (const DesktopRecord& t : templates.records) {
        templateNames[t.uuid] = t.name;
    }

    return format(desktops.records, templateNames);
}

string ListVDIsCommand::format(
    const vector<DesktopRecord>& desktops,
    const map<string, string>& templateNames
) {
    LogSpan formatting("output.format", LogLevel::Debug);
    if (desktops.empty()) {
        return "No virtual desktops found.";
    }

    // Template labels and the started/off tally in one pass.
    vector<string> labels;

    int started = 0;
    int off = 0;

    for (const DesktopRecord& d : desktops) {
        labels.push_back(templateLabel(d, templateNames));

        if (d.localStatus == "started") {
            ++started;
        }
        else if (d.localStatus == "off") {
            ++off;
        }
    }

    size_t numWidth = to_string(desktops.size()).size();
    size_t nameWidth = 4;      // "NAME"
    size_t typeWidth = 4;      // "TYPE"
    size_t statusWidth = 6;    // "STATUS"
    size_t userWidth = 4;      // "USER"
    size_t templateWidth = 8;  // "TEMPLATE"
    size_t osWidth = 2;        // "OS"

    for (size_t i = 0; i < desktops.size(); ++i) {
        nameWidth = max(nameWidth, desktops[i].name.size());
        typeWidth = max(typeWidth, shortType(desktops[i].type).size());
        statusWidth = max(statusWidth, desktops[i].localStatus.size());
        userWidth = max(userWidth, desktops[i].userName.size());
        templateWidth = max(templateWidth, labels[i].size());
        osWidth = max(osWidth, desktops[i].osType.size());
    }

    string out;

    out += Format::padLeft("#", numWidth) + "  "
        + Format::padRight("NAME", nameWidth) + "  "
        + Format::padRight("TYPE", typeWidth) + "  "
        + Format::padRight("STATUS", statusWidth) + "  "
        + Format::padRight("USER", userWidth) + "  "
        + Format::padRight("TEMPLATE", templateWidth) + "  "
        + Format::padRight("OS", osWidth) + "  "
        + Format::padLeft("vCPU", 4) + "  "
        + Format::padLeft("RAM(MB)", 7) + "  "
        + Format::padRight("HOST", 4) + "  "
        + "UUID";

    out += "\n";

    out += string(numWidth, '-') + "  "
        + string(nameWidth, '-') + "  "
        + string(typeWidth, '-') + "  "
        + string(statusWidth, '-') + "  "
        + string(userWidth, '-') + "  "
        + string(templateWidth, '-') + "  "
        + string(osWidth, '-') + "  "
        + string(4, '-') + "  "
        + string(7, '-') + "  "
        + string(4, '-') + "  "
        + string(36, '-');

    out += "\n";

    for (size_t i = 0; i < desktops.size(); ++i) {
        const DesktopRecord& d = desktops[i];

        out += Format::padLeft(to_string(d.index), numWidth) + "  "
            + Format::padRight(d.name, nameWidth) + "  "
            + Format::padRight(shortType(d.type), typeWidth) + "  "
            + Format::padRight(
                d.localStatus.empty() ? "-" : d.localStatus,
                statusWidth
            ) + "  "
            + Format::padRight(
                d.userName.empty() ? "-" : d.userName,
                userWidth
            ) + "  "
            + Format::padRight(labels[i], templateWidth) + "  "
            + Format::padRight(d.osType, osWidth) + "  "
            + Format::padLeft(to_string(d.vcpu()), 4) + "  "
            + Format::padLeft(to_string(d.memoryMb), 7) + "  "
            + Format::padRight(
                d.clusterHost.empty() ? "-" : d.clusterHost,
                4
            ) + "  "
            + d.uuid;

        out += "\n";
    }

    out += "\nTotal: " + to_string(desktops.size()) + " desktop(s)"
        + "  |  started: " + to_string(started)
        + "  |  off: " + to_string(off);

    return out;
}

}
