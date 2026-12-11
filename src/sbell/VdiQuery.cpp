#include <pvm/logging/Logger.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <pvm/core/Convert.hpp>
#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>
#include <pvm/sbell/Constants.hpp>

#include <string>
#include <vector>

using namespace std;

namespace pvm {

const vector<string>& VdiQuery::desktopTypes() {
    // Desktop families, in listing order (see the VERIFY notes on the
    // type strings in sbell/Constants.hpp — the single change point).
    static const vector<string> types = {
        sbell::kTypeDesktop,
        sbell::kTypeDesktopLite,
        sbell::kTypeDesktopApp,
        sbell::kTypeDesktopClone,
        sbell::kTypeDesktopLink,
    };

    return types;
}

const string& VdiQuery::templateType() {
    static const string type = sbell::kTypeTemplate;

    return type;
}

namespace {
VdiQuery::DesktopList mergeDesktops(const vector<string>& responses) {
    VdiQuery::DesktopList result;
    const auto& types = VdiQuery::desktopTypes();
    for (size_t i = 0; i < types.size(); ++i) {
        if (!SbellClient::isSuccess(responses[i])) {
            if (i == 0) {
                result.failureRaw = responses[i];
                return result;
            }
            Logger::instance().event(LogLevel::Warn, "inventory.family_skipped", {{"family_type", types[i]}});
            continue;
        }
        auto parsed = VdiQuery::parseDesktops(responses[i], types[i]);
        result.records.insert(result.records.end(), parsed.begin(), parsed.end());
    }
    for (size_t i = 0; i < result.records.size(); ++i) result.records[i].index = static_cast<int>(i + 1);
    return result;
}
VdiQuery::DesktopList parseTemplates(const string& xml) {
    VdiQuery::DesktopList result;
    if (!SbellClient::isSuccess(xml)) result.failureRaw = xml;
    else result.records = VdiQuery::parseDesktops(xml, VdiQuery::templateType());
    return result;
}
}

string VdiQuery::fetch(SbellClient& client, const string& type) {
    return client.queryObjects({type}).front();
}

VdiQuery::DesktopList VdiQuery::fetchAllDesktops(SbellClient& client) {
    LogSpan batch("inventory.desktop_families", LogLevel::Debug);
    auto result = mergeDesktops(client.queryObjects(desktopTypes()));
    if (client.inventory() && result.failureRaw.empty()) client.inventory()->replaceDesktops(result.records);
    batch.finish(result.failureRaw.empty() ? "success" : "failed", {{"record_count", result.records.size()}});
    return result;
}

VdiQuery::Inventory VdiQuery::fetchInventory(SbellClient& client) {
    LogSpan inventory("inventory.all_families", LogLevel::Debug);
    auto types = desktopTypes();
    types.push_back(templateType());
    auto responses = client.queryObjects(types);
    Inventory result{mergeDesktops(responses), parseTemplates(responses.back())};
    if (client.inventory()) {
        if (result.desktops.failureRaw.empty()) client.inventory()->replaceDesktops(result.desktops.records);
        if (result.templates.failureRaw.empty()) client.inventory()->replaceTemplates(result.templates.records);
    }
    inventory.finish(result.desktops.failureRaw.empty() && result.templates.failureRaw.empty()
        ? "success" : "partial_failure");
    return result;
}

VdiQuery::DesktopList VdiQuery::fetchTemplates(SbellClient& client) {
    auto result = parseTemplates(fetch(client, templateType()));
    if (client.inventory() && result.failureRaw.empty()) client.inventory()->replaceTemplates(result.records);
    return result;
}

vector<DesktopRecord> VdiQuery::parseDesktops(const string& xml, const string& familyType) {
    LogSpan parse("inventory.parse", LogLevel::Debug, {{"family", "Desktop"}, {"family_type", familyType}, {"response_bytes", xml.size()}});
    vector<DesktopRecord> result;

    int index = 0;

    for (
        const string& block :
        Xml::blocks(xml, "<pvm_desktop_obj>", "</pvm_desktop_obj>")
    ) {
        DesktopRecord d;

        d.index = ++index;
        d.raw = block;

        // Top-level identity. The object's own <name> follows </uuid>;
        // nested <name>-like tags of xobj_clist connections use different
        // tag names (<cname>, <oside_name>), so they cannot interfere.
        d.uuid = Xml::text(block, "uuid");

        size_t afterUuid = Xml::after(block, "uuid");

        d.name = afterUuid == string::npos
            ? Xml::text(block, "name")
            : Xml::text(block, "name", afterUuid);

        // The object <type> follows <name>. Taking the first <type> in
        // the block would hit the xobj_clist connections ("weak").
        size_t afterName = Xml::after(block, "name");

        d.type = afterName == string::npos
            ? Xml::text(block, "type")
            : Xml::text(block, "type", afterName);

        // First <status> in the block is the object-level one.
        d.objStatus = Xml::text(block, "status");

        d.description = Xml::text(block, "description");
        d.isEnabled = Xml::text(block, "is_enabled");

        // Object-level <ha_enabled> comes before the cluster one.
        d.haEnabled = Xml::text(block, "ha_enabled");

        d.created = Xml::text(block, "created_datetime");
        d.modified = Xml::text(block, "modified_datetime");
        d.createMode = Xml::text(block, "create_mode");
        d.computerName = Xml::text(block, "computer_name");

        // Ownership & mappings (templates leave these empty).
        d.userUuid = Xml::text(block, "user_uuid");
        d.templateUuid = Xml::text(block, "template_uuid");
        d.versionVkey = Xml::text(block, "version_vkey");

        d.zoneId = Xml::text(
            Xml::sub(block, "parent_info"),
            "parent_id"
        );

        d.groupVersion = Xml::text(
            Xml::sub(block, "group_version"),
            "version"
        );

        // Session policies and usage counters. The exact <tag> probes
        // keep <timeout> apart from <timeout_action> and <download>
        // apart from <download_limit> (the closing '>' does not match).
        d.timeout = Convert::toLongLong(Xml::text(block, "timeout"));
        d.timeoutAction = Xml::text(block, "timeout_action");

        d.downloadLimit = Convert::toLongLong(Xml::text(block, "download_limit"));
        d.uploadLimit = Convert::toLongLong(Xml::text(block, "upload_limit"));
        d.useTimeLimit = Convert::toLongLong(Xml::text(block, "use_time_limit"));

        d.downloadUsage = Convert::toLongLong(Xml::text(block, "download"));
        d.uploadUsage = Convert::toLongLong(Xml::text(block, "upload"));
        d.useTimeUsage = Convert::toLongLong(Xml::text(block, "use_time"));

        d.ldapHasJoin = Xml::text(
            Xml::sub(block, "ldap_info"),
            "has_join"
        );

        // Connections: the user name, the zone name and the runtime
        // attachments (only present while the desktop is running).
        for (
            const string& conn :
            Xml::blocks(block, "<xobj_connection>", "</xobj_connection>")
        ) {
            const string cname = Xml::text(conn, "cname");

            if (cname == "perm") {
                d.userName = Xml::text(conn, "oside_name");
            }
            else if (cname == "parent") {
                d.zoneName = Xml::text(conn, "oside_name");
            }
            else if (cname == "vnet-vm" || cname == "run-time") {
                d.runtimeAttachments.push_back(
                    Xml::text(conn, "oside_name")
                    + " [" + Xml::text(conn, "oside_type") + "]"
                );
            }
        }

        // --- virtual_machine block ---
        const string vm = Xml::sub(block, "virtual_machine");

        d.baseUuid = Xml::text(vm, "base_uuid");

        // Power state — <local_status> appears only once.
        d.localStatus = Xml::text(vm, "local_status");

        const string os = Xml::sub(vm, "os");

        d.osType = Xml::text(os, "type");
        d.osVersion = Xml::text(os, "version");
        d.osArch = Xml::text(os, "architecture");

        const string hardware = Xml::sub(vm, "hardware");

        d.machineType = Xml::text(
            Xml::sub(hardware, "emulated_machine"),
            "type"
        );

        const string vcpu = Xml::sub(Xml::sub(hardware, "cpu"), "vcpu");

        d.socket = Convert::toInt(Xml::text(vcpu, "socket"));
        d.core = Convert::toInt(Xml::text(vcpu, "core"));
        d.thread = Convert::toInt(Xml::text(vcpu, "thread"));

        // First <memory> in hardware is the provisioned one; the live
        // usage lives in <vm_process><memory> below.
        d.memoryMb = Convert::toInt(
            Xml::text(Xml::sub(hardware, "memory"), "size")
        );

        // Console (hardware/console) — passwords are never read.
        const string console = Xml::sub(hardware, "console");

        d.consoleType = Xml::text(console, "type");
        d.consolePort = Xml::text(console, "port");
        d.consoleBind = Xml::text(console, "bind_address");
        d.consolePasswordEnable = Xml::text(console, "password_enable");
        d.consoleBrokerActive = Xml::text(
            Xml::sub(console, "broker_info"),
            "active"
        );

        // Cluster — note <cluster_status> does not match the <cluster>
        // probe, and the first <host> in <cluster> is the configured one.
        const string cluster = Xml::sub(vm, "cluster");

        d.autoStart = Xml::text(cluster, "auto_start");
        d.alwaysOn = Xml::text(cluster, "always_on");
        d.clusterHost = Xml::text(cluster, "host");

        const string clusterStatus = Xml::sub(cluster, "cluster_status");

        d.clusterStatus = Xml::text(clusterStatus, "status");
        d.qemuVersion = Xml::text(clusterStatus, "qemu_version");
        d.activeTask = Xml::text(
            Xml::sub(clusterStatus, "task_state"),
            "active_task"
        );

        // Live usage (0 while off).
        const string process = Xml::sub(vm, "vm_process");

        d.cpuUsage = Convert::toDouble(Xml::text(process, "cpu_usage"));
        d.memUsageBytes = Convert::toLongLong(Xml::text(process, "memory"));

        // Usage quota.
        const string duration = Xml::sub(
            Xml::sub(vm, "resource_quota"),
            "duration_on"
        );

        d.quota = Convert::toLongLong(Xml::text(duration, "quota"));
        d.quotaType = Xml::text(duration, "quota_type");

        result.push_back(d);
    }

    parse.finish("success", {{"record_count", result.size()}, {"family_type", familyType}});
    return result;
}

}
