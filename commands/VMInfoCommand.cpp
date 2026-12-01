#include "VMInfoCommand.hpp"

#include "../utils/Format.hpp"
#include "../utils/Xml.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

bool allDigits(const string& value) {
    if (value.empty()) {
        return false;
    }

    for (char c : value) {
        if (!isdigit((unsigned char) c)) {
            return false;
        }
    }

    return true;
}

// Builds the "N candidates" error when an identifier matches several VMs.
string ambiguousError(
    const string& id,
    const vector<VmRecord>& vms,
    const vector<int>& matches
) {
    string message =
        "Ambiguous identifier '" + id + "' matches "
        + to_string(matches.size()) + " VMs:";

    for (int index : matches) {
        message += "\n  #" + to_string(vms[index].index)
            + "  " + vms[index].name
            + "  (" + vms[index].uuid + ")";
    }

    message += "\nUse the row number or the full UUID.";

    return message;
}

}

VMInfoCommand::VMInfoCommand(
    SbellClient& client,
    const vector<string>& args
)
    : BaseCommand(client),
      args(args) {

}

string VMInfoCommand::execute() {
    if (args.size() != 2) {
        throw runtime_error(
            "Usage: sbell-client vm-info <number|uuid|name>"
        );
    }

    string xml = ObjectsQuery::fetch(client);

    // UnAuthorized / error payloads go out untouched so CliApp can react.
    if (!ObjectsQuery::isSuccess(xml)) {
        return xml;
    }

    vector<VmRecord> vms = ObjectsQuery::parseVms(xml);

    // Throws with a helpful message when the identifier does not resolve.
    int index = resolve(vms, args[1]);

    return formatDetail(vms[index]);
}

int VMInfoCommand::resolve(const vector<VmRecord>& vms, const string& id) {
    if (vms.empty()) {
        throw runtime_error(
            "No virtual machines found."
        );
    }

    if (id.empty()) {
        throw runtime_error(
            "Usage: sbell-client vm-info <number|uuid|name>"
        );
    }

    // 1) Row number from `vms` / `vm-status`.
    if (allDigits(id)) {
        long number = stol(id);

        if (number < 1 || number > (long) vms.size()) {
            throw runtime_error(
                "No VM with number " + id
                + " (available: 1.." + to_string(vms.size()) + ")."
                + " Run 'sbell-client vms' to list them."
            );
        }

        return (int) (number - 1);
    }

    const string needle = Format::toLower(id);

    vector<int> matches;

    // 2a) Full UUID (case-insensitive).
    for (size_t i = 0; i < vms.size(); ++i) {
        if (Format::toLower(vms[i].uuid) == needle) {
            matches.push_back((int) i);
        }
    }

    // 2b) UUID prefix — at least 8 characters, to stay unambiguous in
    // practice (128-bit UUIDs share 8-char prefixes very rarely).
    if (matches.empty() && id.size() >= 8) {
        for (size_t i = 0; i < vms.size(); ++i) {
            if (
                Format::toLower(vms[i].uuid)
                    .rfind(needle, 0) == 0
            ) {
                matches.push_back((int) i);
            }
        }
    }

    if (matches.size() == 1) {
        return matches[0];
    }

    if (matches.size() > 1) {
        throw runtime_error(ambiguousError(id, vms, matches));
    }

    // 3a) Exact name.
    for (size_t i = 0; i < vms.size(); ++i) {
        if (vms[i].name == id) {
            matches.push_back((int) i);
        }
    }

    if (matches.size() == 1) {
        return matches[0];
    }

    if (matches.size() > 1) {
        throw runtime_error(ambiguousError(id, vms, matches));
    }

    // 3b) Case-insensitive name.
    for (size_t i = 0; i < vms.size(); ++i) {
        if (Format::toLower(vms[i].name) == needle) {
            matches.push_back((int) i);
        }
    }

    if (matches.size() == 1) {
        return matches[0];
    }

    if (matches.size() > 1) {
        throw runtime_error(ambiguousError(id, vms, matches));
    }

    throw runtime_error(
        "No VM matches '" + id + "'."
        + " Run 'sbell-client vms' to list them."
    );
}

string VMInfoCommand::formatDetail(const VmRecord& vm) {
    ostringstream out;

    out << "VM #" << vm.index << ": " << vm.name << "\n";

    out << "  UUID          : " << vm.uuid << "\n";

    out << "  Status        : "
        << (vm.localStatus.empty() ? "-" : vm.localStatus);

    if (!vm.clusterStatus.empty()) {
        out << " (cluster: " << vm.clusterStatus << ")";
    }

    if (!vm.host.empty()) {
        out << ", host " << vm.host;
    }

    out << "\n";

    out << "  Enabled       : "
        << (vm.isEnabled.empty() ? "-" : vm.isEnabled)
        << "   HA: "
        << (vm.haEnabled.empty() ? "-" : vm.haEnabled)
        << "\n";

    if (!vm.description.empty()) {
        // Descriptions may contain raw newlines; print them as they are.
        out << "  Description   : " << vm.description << "\n";
    }

    out << "  Created       : " << vm.created << "\n";
    out << "  Modified      : " << vm.modified << "\n";

    out << "  OS            : " << vm.osType
        << " / " << vm.osVersion
        << " / " << vm.osArch
        << "\n";

    out << "  Machine       : " << vm.machineType << "\n";

    out << "  CPU           : " << vm.socket << " socket(s) x "
        << vm.core << " core(s) x "
        << vm.thread << " thread(s) = "
        << vm.vcpu() << " vCPU"
        << "\n";

    out << "  Memory        : " << vm.memoryMb << " MB\n";

    if (!vm.consoleType.empty()) {
        out << "  Console       : " << vm.consoleType
            << " port " << vm.consolePort
            << " (bind " << vm.consoleBind << ")"
            << "\n";
    }

    // --- Disks (from disk_list) ---
    const string diskList = Xml::sub(
        Xml::sub(vm.raw, "disk_manager"),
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
        long long size = Format::toLongLong(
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
        Xml::sub(vm.raw, "net_adaptor_list"),
        "<net_adaptor>",
        "</net_adaptor>"
    );

    out << "  NICs          : " << nics.size() << "\n";

    for (const string& nic : nics) {
        string name = Xml::text(nic, "name");
        string device = Xml::text(nic, "device");
        string mac = Xml::text(nic, "macaddr");
        string vswitch = Xml::text(nic, "vswitch");

        out << "    - "
            << (name.empty() ? "(unnamed)" : name)
            << ": " << (device.empty() ? "?" : device)
            << ", " << (mac.empty() ? "?" : mac)
            << ", vswitch " << (vswitch.empty() ? "-" : vswitch)
            << "\n";
    }

    // --- Live usage ---
    ostringstream cpu;
    cpu << fixed;
    cpu.precision(2);
    cpu << vm.cpuUsage;

    out << "  Live usage    : cpu " << cpu.str()
        << "%, mem " << (vm.memUsageBytes / (1024 * 1024))
        << " MiB\n";

    // --- Object links (xobj_clist) ---
    vector<string> links = Xml::blocks(
        Xml::sub(vm.raw, "xobj_clist"),
        "<xobj_connection>",
        "</xobj_connection>"
    );

    out << "  Object links  : " << links.size() << "\n";

    for (const string& link : links) {
        string cname = Xml::text(link, "cname");
        string crole = Xml::text(link, "crole");
        string osideName = Xml::text(link, "oside_name");
        string osideType = Xml::text(link, "oside_type");

        out << "    - "
            << (cname.empty() ? "?" : cname)
            << " (" << (crole.empty() ? "-" : crole) << ")"
            << " -> " << (osideName.empty() ? "?" : osideName)
            << " [" << (osideType.empty() ? "?" : osideType) << "]"
            << "\n";
    }

    return out.str();
}
