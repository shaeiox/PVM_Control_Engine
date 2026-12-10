#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/VDIStatusCommand.hpp>

#include <pvm/core/IdentifierResolver.hpp>

#include <pvm/core/Convert.hpp>
#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>

#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

VDIStatusCommand::VDIStatusCommand(
    SbellClient& client,
    const string& id
)
    : BaseCommand(client),
      id(id) {

}

string VDIStatusCommand::execute() {
    VdiQuery::DesktopList list = VdiQuery::fetchAllDesktops(client);

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!list.failureRaw.empty()) {
        throw BackendFailure(list.failureRaw);
    }

    vector<Identifiable> items;

    for (const DesktopRecord& d : list.records) {
        items.push_back({d.index, d.name, d.uuid});
    }

    // Throws with a helpful message when the identifier does not resolve.
    int index = IdentifierResolver::resolve(
        items,
        id,
        "Desktop",
        "vdis",
        "No virtual desktops found."
    );

    const DesktopRecord& d = list.records[index];

    // Template name for the detail view — best effort: a failed or
    // missing template lookup falls back to the raw uuid inside the
    // formatter and must not fail the command.
    string templateName;

    VdiQuery::DesktopList templates = VdiQuery::fetchTemplates(client);

    for (const DesktopRecord& t : templates.records) {
        if (t.uuid == d.templateUuid) {
            templateName = t.name;

            break;
        }
    }

    return formatDetail(d, templateName);
}

string VDIStatusCommand::formatDetail(
    const DesktopRecord& d,
    const string& templateName
) {
    LogSpan formatting("output.format", LogLevel::Debug);
    ostringstream out;

    // Templates share this view; ownership lines make no sense there.
    const bool isTemplate = (d.type == VdiQuery::templateType());

    out << (isTemplate ? "Template #" : "Desktop #")
        << d.index << ": " << d.name << "\n";

    out << "  Type          : "
        << (d.type.empty() ? "-" : d.type) << "\n";

    out << "  UUID          : " << d.uuid << "\n";

    out << "  Status        : "
        << (d.localStatus.empty() ? "-" : d.localStatus);

    if (!d.clusterStatus.empty()) {
        out << " (cluster: " << d.clusterStatus << ")";
    }

    if (!d.clusterHost.empty()) {
        out << ", host " << d.clusterHost;
    }

    out << "\n";

    out << "  Enabled       : "
        << (d.isEnabled.empty() ? "-" : d.isEnabled)
        << "   HA: "
        << (d.haEnabled.empty() ? "-" : d.haEnabled)
        << "\n";

    out << "  Computer name : "
        << (d.computerName.empty() ? "-" : d.computerName) << "\n";

    if (!isTemplate) {
        out << "  User          : "
            << (d.userName.empty() ? "-" : d.userName)
            << (d.userUuid.empty() ? "" : " (" + d.userUuid + ")")
            << "\n";

        out << "  Zone          : "
            << (d.zoneName.empty() ? "-" : d.zoneName) << "\n";

        // Template: resolved name, or the raw uuid when the lookup
        // missed.
        if (!templateName.empty()) {
            out << "  Template      : " << templateName << "\n";
        }
        else if (!d.templateUuid.empty()) {
            out << "  Template      : " << d.templateUuid << "\n";
        }
        else {
            out << "  Template      : -\n";
        }
    }

    if (!d.description.empty()) {
        // Descriptions may contain raw newlines; print them as they are.
        out << "  Description   : " << d.description << "\n";
    }

    out << "  Created       : " << d.created << "\n";
    out << "  Modified      : " << d.modified << "\n";
    out << "  Create mode   : "
        << (d.createMode.empty() ? "-" : d.createMode)
        << "   LDAP joined: "
        << (d.ldapHasJoin.empty() ? "-" : d.ldapHasJoin)
        << "\n";

    out << "\n";

    out << "  OS            : " << d.osType
        << " / " << d.osVersion
        << " / " << d.osArch << "\n";

    out << "  Machine       : "
        << (d.machineType.empty() ? "-" : d.machineType) << "\n";

    out << "  CPU           : " << d.socket << " socket(s) x "
        << d.core << " core(s) x "
        << d.thread << " thread(s) = "
        << d.vcpu() << " vCPU\n";

    out << "  Memory        : " << d.memoryMb << " MB\n";

    // --- Disks (from disk_list) ---
    const string hardware = Xml::sub(
        Xml::sub(d.raw, "virtual_machine"),
        "hardware"
    );

    const string diskList = Xml::sub(
        Xml::sub(hardware, "disk_manager"),
        "disk_list"
    );

    vector<string> disks = Xml::blocks(diskList, "<disk>", "</disk>");

    out << "  Disks         : " << disks.size() << "\n";

    for (const string& disk : disks) {
        string name = Xml::text(disk, "name");
        string media = Xml::text(disk, "media");
        string controller = Xml::text(disk, "controller");
        string slot = Xml::text(disk, "slot");

        const string params = Xml::sub(disk, "create_params");

        string format = Xml::text(params, "disk_format");
        long long size = Convert::toLongLong(
            Xml::text(params, "total_size")
        );

        out << "    - "
            << (name.empty() ? "(unnamed)" : name)
            << ": " << (media.empty() ? "?" : media)
            << " on " << (controller.empty() ? "?" : controller)
            << "/" << (slot.empty() ? "?" : slot)
            << ", " << (format.empty() ? "?" : format)
            << ", " << Format::formatBytes(size)
            << "\n";
    }

    // --- NICs (from net_adaptor_list) ---
    vector<string> nics = Xml::blocks(
        Xml::sub(hardware, "net_adaptor_list"),
        "<net_adaptor>",
        "</net_adaptor>"
    );

    out << "  NICs          : " << nics.size() << "\n";

    for (const string& nic : nics) {
        string name = Xml::text(nic, "name");
        string device = Xml::text(nic, "device");
        string mac = Xml::text(nic, "macaddr");
        string vswitch = Xml::text(nic, "vswitch");
        string tap = Xml::text(nic, "tap_name");

        out << "    - "
            << (name.empty() ? "(unnamed)" : name)
            << ": " << (device.empty() ? "?" : device)
            << ", " << (mac.empty() ? "?" : mac)
            << ", vswitch " << (vswitch.empty() ? "-" : vswitch);

        if (!tap.empty()) {
            out << ", tap " << tap;
        }

        out << "\n";
    }

    // --- Console (passwords are never parsed, so never shown) ---
    out << "  Console       : "
        << (d.consoleType.empty() ? "-" : d.consoleType);

    if (!d.consolePort.empty()) {
        out << " port " << d.consolePort;
    }

    if (!d.consoleBind.empty()) {
        out << " (bind " << d.consoleBind << ")";
    }

    if (!d.consolePasswordEnable.empty()) {
        out << ", password " << d.consolePasswordEnable;
    }

    if (!d.consoleBrokerActive.empty()) {
        out << ", broker " << d.consoleBrokerActive;
    }

    out << "\n";

    // --- Cluster ---
    out << "  Cluster       : host "
        << (d.clusterHost.empty() ? "-" : d.clusterHost)
        << ", auto start "
        << (d.autoStart.empty() ? "-" : d.autoStart)
        << ", always on "
        << (d.alwaysOn.empty() ? "-" : d.alwaysOn);

    if (!d.activeTask.empty() && d.activeTask != "none") {
        out << ", active task " << d.activeTask;
    }

    if (!d.qemuVersion.empty()) {
        out << ", qemu " << d.qemuVersion;
    }

    out << "\n";

    // --- Live usage ---
    ostringstream cpu;
    cpu << fixed;
    cpu.precision(2);
    cpu << d.cpuUsage;

    out << "  Live usage    : cpu " << cpu.str()
        << "%, mem " << (d.memUsageBytes / (1024 * 1024))
        << " MiB\n";

    // --- Runtime attachments (only present while the desktop runs) ---
    if (!d.runtimeAttachments.empty()) {
        out << "  Runtime       : " << d.runtimeAttachments.size() << "\n";

        for (const string& attachment : d.runtimeAttachments) {
            out << "    - " << attachment << "\n";
        }
    }

    // --- Policies & counters (units as reported by sbell) ---
    // Session policies and usage counters only apply to desktops; a
    // template has none of them, so printing zeros would mislead.
    if (!isTemplate) {
        out << "  Policy        : timeout " << d.timeout
            << " (" << (d.timeoutAction.empty() ? "-" : d.timeoutAction)
            << "), download_limit " << d.downloadLimit
            << ", upload_limit " << d.uploadLimit
            << ", use_time_limit " << d.useTimeLimit << "\n";

        out << "  Usage         : download " << d.downloadUsage
            << ", upload " << d.uploadUsage
            << ", use_time " << d.useTimeUsage << "\n";

        out << "  Quota         : duration_on " << d.quota
            << " " << (d.quotaType.empty() ? "-" : d.quotaType) << "\n";
    }

    if (!d.versionVkey.empty()) {
        out << "  Version key   : " << d.versionVkey
            << " (group version "
            << (d.groupVersion.empty() ? "-" : d.groupVersion)
            << ")\n";
    }

    return out.str();
}

}
