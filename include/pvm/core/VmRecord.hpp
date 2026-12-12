#pragma once

#include <string>

namespace pvm {

// One <pvm_vmm_obj> of type pvm_vmm_virtual_machine, flattened for display.
struct VmRecord {
    int index = 0;                 // 1-based position in server order

    std::string uuid;
    std::string name;
    std::string description;
    std::string objStatus;         // object <status>: normal / ...
    std::string isEnabled;
    std::string haEnabled;
    std::string created;
    std::string modified;

    std::string osType;
    std::string osVersion;
    std::string osArch;

    std::string machineType;
    int socket = 0;
    int core = 0;
    int thread = 0;
    int memoryMb = 0;

    std::string localStatus;       // off / started
    std::string clusterStatus;     // <cluster_status><status>
    std::string host;              // configured host id
    std::string qemuVersion;

    double cpuUsage = 0;           // <vm_process><cpu_usage>, percent
    long long memUsageBytes = 0;   // <vm_process><memory>, bytes

    std::string consoleType;
    std::string consolePort;
    std::string consoleBind;

    int diskCount = 0;
    int nicCount = 0;

    std::string raw;               // inner XML of the object (used by vm-info)

    // Brief:
    // Computes the total virtual CPU count for this VM.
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
