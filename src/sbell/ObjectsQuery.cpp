#include <pvm/logging/Logger.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>

#include <pvm/core/Convert.hpp>
#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>
#include <pvm/sbell/Constants.hpp>

#include <string>
#include <vector>

using namespace std;

namespace pvm {

string ObjectsQuery::fetch(SbellClient& client) {
    LogSpan fetch("inventory.fetch", LogLevel::Debug, {{"family", "VM"}});
    const string params =
        string("<params><query>/objects/object/*[type[text()='")
        + sbell::kTypeVm
        + "']]</query></params>";

    string response = client.execute(
        sbell::kModuleUser,
        sbell::kCmdObjects,
        params
    );
    fetch.finish(SbellClient::isSuccess(response) ? "success" : "failed");
    return response;
}

vector<VmRecord> ObjectsQuery::parseVms(const string& xml, InventorySink* inventory) {
    LogSpan parse("inventory.parse", LogLevel::Debug, {{"family", "VM"}, {"response_bytes", xml.size()}});
    vector<VmRecord> result;

    int index = 0;

    for (
        const string& block :
        Xml::blocks(xml, "<pvm_vmm_obj>", "</pvm_vmm_obj>")
    ) {
        VmRecord vm;

        vm.index = ++index;
        vm.raw = block;

        // Top-level identity. The VM's own <name> follows </uuid>; nested
        // <name> tags (disks, NICs, connections) live deeper, inside
        // <virtual_machine> / <xobj_clist>, so position after </uuid>.
        vm.uuid = Xml::text(block, "uuid");

        size_t afterUuid = Xml::after(block, "uuid");

        vm.name = afterUuid == string::npos
            ? Xml::text(block, "name")
            : Xml::text(block, "name", afterUuid);

        // First <status> in the block is the object-level one.
        vm.objStatus = Xml::text(block, "status");

        vm.description = Xml::text(block, "description");
        vm.isEnabled = Xml::text(block, "is_enabled");

        // VM-level <ha_enabled> comes before <cluster><ha_enabled>.
        vm.haEnabled = Xml::text(block, "ha_enabled");

        vm.created = Xml::text(block, "created_datetime");
        vm.modified = Xml::text(block, "modified_datetime");

        // <os> — scoping here also skips <type>weak</type> of xobj_clist.
        const string os = Xml::sub(block, "os");

        vm.osType = Xml::text(os, "type");
        vm.osVersion = Xml::text(os, "version");
        vm.osArch = Xml::text(os, "architecture");

        // <hardware>
        vm.machineType = Xml::text(
            Xml::sub(block, "emulated_machine"),
            "type"
        );

        const string cpu = Xml::sub(block, "cpu"); // hardware <cpu> is first
        const string vcpu = Xml::sub(cpu, "vcpu");

        vm.socket = Convert::toInt(Xml::text(vcpu, "socket"));
        vm.core = Convert::toInt(Xml::text(vcpu, "core"));
        vm.thread = Convert::toInt(Xml::text(vcpu, "thread"));

        // First <memory> is the hardware one; <vm_process><memory> comes
        // later and holds live usage instead.
        vm.memoryMb = Convert::toInt(
            Xml::text(Xml::sub(block, "memory"), "size")
        );

        // Power state — <local_status> appears only once, inside
        // <virtual_machine> (off / started).
        vm.localStatus = Xml::text(block, "local_status");

        // <cluster> — note <cluster_status> does not match the <cluster> probe.
        const string cluster = Xml::sub(block, "cluster");

        // First <status> inside <cluster> is <cluster_status><status>.
        vm.clusterStatus = Xml::text(cluster, "status");

        // First <host> inside <cluster> is the configured host id.
        vm.host = Xml::text(cluster, "host");

        vm.qemuVersion = Xml::text(
            Xml::sub(cluster, "cluster_status"),
            "qemu_version"
        );

        // <vm_process> — live usage (0 while the VM is off).
        const string process = Xml::sub(block, "vm_process");

        vm.cpuUsage = Convert::toDouble(Xml::text(process, "cpu_usage"));
        vm.memUsageBytes = Convert::toLongLong(Xml::text(process, "memory"));

        // <console>
        const string console = Xml::sub(block, "console");

        vm.consoleType = Xml::text(console, "type");
        vm.consolePort = Xml::text(console, "port");
        vm.consoleBind = Xml::text(console, "bind_address");

        // Counts for the table views; vm-info re-parses vm.raw for details.
        // <disk_list/> (self-closing) yields "" -> zero disks, as intended.
        const string diskList = Xml::sub(
            Xml::sub(block, "disk_manager"),
            "disk_list"
        );

        vm.diskCount = (int) Xml::blocks(
            diskList,
            "<disk>",
            "</disk>"
        ).size();

        const string nics = Xml::sub(block, "net_adaptor_list");

        vm.nicCount = (int) Xml::blocks(
            nics,
            "<net_adaptor>",
            "</net_adaptor>"
        ).size();

        result.push_back(vm);
    }

    if (inventory) inventory->replaceVms(result);
    parse.finish("success", {{"record_count", result.size()}});
    return result;
}

}
