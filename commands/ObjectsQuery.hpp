#pragma once

#include "../client/SbellClient.hpp"

#include <string>
#include <vector>

using namespace std;

// One <pvm_vmm_obj> of type pvm_vmm_virtual_machine, flattened for display.
struct VmRecord {
    int index = 0;                 // 1-based position in server order

    string uuid;
    string name;
    string description;
    string objStatus;              // object <status>: normal / ...
    string isEnabled;
    string haEnabled;
    string created;
    string modified;

    string osType;
    string osVersion;
    string osArch;

    string machineType;
    int socket = 0;
    int core = 0;
    int thread = 0;
    int memoryMb = 0;

    string localStatus;            // off / started
    string clusterStatus;          // <cluster_status><status>
    string host;                   // configured host id
    string qemuVersion;

    double cpuUsage = 0;           // <vm_process><cpu_usage>, percent
    long long memUsageBytes = 0;   // <vm_process><memory>, bytes

    string consoleType;
    string consolePort;
    string consoleBind;

    int diskCount = 0;
    int nicCount = 0;

    string raw;                    // inner XML of the object (used by vm-info)

    int vcpu() const {
        return socket * core * thread;
    }
};

// The single sbell call shared by every VM-facing command:
//
//   sbell user objects
//     "<params><query>/objects/object/*[type[text()='pvm_vmm_virtual_machine']]</query></params>"
//     "$Token"
//
// Parsing lives here too (parseVms) so each command only formats its own
// view: commands stay independent classes with no duplicated XML logic.
class ObjectsQuery {
public:
    // Runs the query and returns sbell's raw response.
    static string fetch(SbellClient& client);

    // True when the response carries <status>success</status>.
    // UnAuthorized and error answers are NOT successes: commands pass such
    // responses through untouched so CliApp can show its login hint.
    static bool isSuccess(const string& xml);

    // Flattens every <pvm_vmm_obj> into a VmRecord, numbered in server order.
    static vector<VmRecord> parseVms(const string& xml);
};
