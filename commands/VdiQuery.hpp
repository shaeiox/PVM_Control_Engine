#pragma once

#include "../client/SbellClient.hpp"

#include <string>
#include <vector>

using namespace std;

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

    string uuid;
    string name;
    string type;                   // pvm_desktop_lite_virtual_desktop / ...
    string objStatus;              // object <status>: normal / ...
    string description;
    string isEnabled;
    string haEnabled;
    string created;
    string modified;
    string createMode;
    string computerName;

    // Ownership & mappings (empty on templates).
    string userUuid;
    string userName;               // <perm> connection in xobj_clist
    string templateUuid;           // -> pvm_desktop_template
    string zoneId;                 // parent_info/parent_id
    string zoneName;               // <parent> connection in xobj_clist
    string versionVkey;
    string groupVersion;

    // Virtual machine block.
    string baseUuid;
    string machineType;
    string localStatus;            // off / started
    string osType;
    string osVersion;
    string osArch;
    int socket = 0;
    int core = 0;
    int thread = 0;
    int memoryMb = 0;

    // Console (hardware/console) — no passwords.
    string consoleType;
    string consolePort;
    string consoleBind;
    string consolePasswordEnable;
    string consoleBrokerActive;

    // Cluster.
    string clusterHost;
    string clusterStatus;
    string activeTask;
    string autoStart;
    string alwaysOn;
    string qemuVersion;

    // Live usage (0 while off).
    double cpuUsage = 0;
    long long memUsageBytes = 0;

    // Runtime attachments (tap / virtual flash objects, only while
    // started), as "name [type]" strings.
    vector<string> runtimeAttachments;

    // Session policies & usage counters (units as reported by sbell).
    long long timeout = 0;
    string timeoutAction;
    long long downloadLimit = 0;
    long long uploadLimit = 0;
    long long useTimeLimit = 0;
    long long downloadUsage = 0;
    long long uploadUsage = 0;
    long long useTimeUsage = 0;
    long long quota = 0;
    string quotaType;
    string ldapHasJoin;

    string raw;                    // inner XML of the object (used by vdi status)

    int vcpu() const {
        return socket * core * thread;
    }
};

// The sbell queries behind the `vdis` / `vdi` commands.
//
// Desktops are listed through the same `sbell user objects` endpoint as
// VMs, filtered by object type. fetchAllDesktops() walks the type table
// in desktopTypes() and merges the families into ONE numbered list —
// that numbering is shared by `vdis`, `vdi status`, the template counts
// and `vdi <action>`, so row numbers always agree with what the user saw.
class VdiQuery {
public:
    // Either the parsed records or the raw failure payload (UnAuthorized
    // / error) to pass through untouched so CliApp can react.
    struct DesktopList {
        vector<DesktopRecord> records;
        string failureRaw;
    };

    // Desktop families in listing order. The lite type is the verified
    // one; the app/clone/link strings follow the same naming pattern but
    // are UNVERIFIED placeholders — a wrong string simply yields zero
    // records. Fixing the table here is the single change point.
    static const vector<string>& desktopTypes();

    // The template family type (single change point for the string).
    static const string& templateType();

    // Runs the query for one type and returns sbell's raw response.
    static string fetch(SbellClient& client, const string& type);

    // True when the response carries <status>success</status>.
    static bool isSuccess(const string& xml);

    // All desktop families merged and renumbered 1..N. A failed query on
    // the verified (first) type surfaces as failureRaw; failures on
    // unverified placeholder types are skipped best-effort.
    static DesktopList fetchAllDesktops(SbellClient& client);

    // The template family (pvm_desktop_template).
    static DesktopList fetchTemplates(SbellClient& client);

    // Flattens every <pvm_desktop_obj> into a DesktopRecord, numbered in
    // response order (fetchAllDesktops renumbers the merged list).
    static vector<DesktopRecord> parseDesktops(const string& xml);
};
