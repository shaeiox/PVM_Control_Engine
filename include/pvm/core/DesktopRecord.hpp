#pragma once

#include <string>
#include <vector>

namespace pvm {

// One <pvm_desktop_obj> flattened for display: either a virtual desktop
// (type pvm_desktop_lite_virtual_desktop and its app/clone/link family
// siblings) or a desktop template (pvm_desktop_template). Templates fill
// the same struct; ownership fields simply stay empty on them.
//
// Password-bearing fields (admin_password, ard_password, console
// password) are deliberately NOT parsed anywhere in this layer, so they
// can never reach the terminal.
struct DesktopRecord {
    int index = 0;                 // 1-based position in the merged list

    std::string uuid;
    std::string name;
    std::string type;              // pvm_desktop_lite_virtual_desktop / ...
    std::string objStatus;         // object <status>: normal / ...
    std::string description;
    std::string isEnabled;
    std::string haEnabled;
    std::string created;
    std::string modified;
    std::string createMode;
    std::string computerName;

    // Ownership & mappings (empty on templates).
    std::string userUuid;
    std::string userName;          // <perm> connection in xobj_clist
    std::string templateUuid;      // -> pvm_desktop_template
    std::string zoneId;            // parent_info/parent_id
    std::string zoneName;          // <parent> connection in xobj_clist
    std::string versionVkey;
    std::string groupVersion;

    // Virtual machine block.
    std::string baseUuid;
    std::string machineType;
    std::string localStatus;       // off / started
    std::string osType;
    std::string osVersion;
    std::string osArch;
    int socket = 0;
    int core = 0;
    int thread = 0;
    int memoryMb = 0;

    // Console (hardware/console) — no passwords.
    std::string consoleType;
    std::string consolePort;
    std::string consoleBind;
    std::string consolePasswordEnable;
    std::string consoleBrokerActive;

    // Cluster.
    std::string clusterHost;
    std::string clusterStatus;
    std::string activeTask;
    std::string autoStart;
    std::string alwaysOn;
    std::string qemuVersion;

    // Live usage (0 while off).
    double cpuUsage = 0;
    long long memUsageBytes = 0;

    // Runtime attachments (tap / virtual flash objects, only while
    // started), as "name [type]" strings.
    std::vector<std::string> runtimeAttachments;

    // Session policies & usage counters (units as reported by sbell).
    long long timeout = 0;
    std::string timeoutAction;
    long long downloadLimit = 0;
    long long uploadLimit = 0;
    long long useTimeLimit = 0;
    long long downloadUsage = 0;
    long long uploadUsage = 0;
    long long useTimeUsage = 0;
    long long quota = 0;
    std::string quotaType;
    std::string ldapHasJoin;

    std::string raw;               // inner XML of the object (used by vdi status)

    // Brief:
    // Computes the total virtual CPU count for this desktop or template.
    //
    // Algorithm:
    // 1. Multiplies socket * core * thread.
    // 2. Returns the product.
    //
    // Parameters:
    // - None (uses the socket, core, and thread members of this record).
    //
    // Returns:
    // - The total vCPU count as an integer.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    int vcpu() const {
        return socket * core * thread;
    }
};

}
