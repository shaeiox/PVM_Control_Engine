#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/VMInfoCommand.hpp>

#include <pvm/core/IdentifierResolver.hpp>

#include <pvm/core/Convert.hpp>
#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

VMInfoCommand::VMInfoCommand(
    SbellClient& client,
    const string& id
)
    : BaseCommand(client),
      id(id) {

}

string VMInfoCommand::execute() {
    string xml = ObjectsQuery::fetch(client);

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!SbellClient::isSuccess(xml)) {
        throw BackendFailure(xml);
    }

    vector<VmRecord> vms = ObjectsQuery::parseVms(xml, client.inventory());

    // Throws with a helpful message when the identifier does not
    // resolve — or when it is missing entirely (usage hint).
    int index = resolve(vms, id);

    return formatDetail(vms[index]);
}

int VMInfoCommand::resolve(const vector<VmRecord>& vms, const string& id) {
    if (id.empty()) {
        throw runtime_error(
            "Usage: pce vm info <number|uuid|name>"
        );
    }

    vector<Identifiable> items;

    for (const VmRecord& vm : vms) {
        items.push_back({vm.index, vm.name, vm.uuid});
    }

    // Same matching order and same error messages as before; the shared
    // resolver also serves the VDI commands.
    return IdentifierResolver::resolve(
        items,
        id,
        "VM",
        "vms",
        "No virtual machines found."
    );
}

string VMInfoCommand::formatDetail(const VmRecord& vm) {
    LogSpan formatting("output.format", LogLevel::Debug);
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

}
