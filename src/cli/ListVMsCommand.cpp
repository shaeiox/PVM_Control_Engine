#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/ListVMsCommand.hpp>

#include <pvm/core/Format.hpp>

#include <string>
#include <vector>

using namespace std;

namespace pvm {

string ListVMsCommand::execute() {
    string xml = ObjectsQuery::fetch(client);

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!SbellClient::isSuccess(xml)) {
        throw BackendFailure(xml);
    }

    return format(ObjectsQuery::parseVms(xml, client.inventory()));
}

string ListVMsCommand::format(const vector<VmRecord>& vms) {
    LogSpan formatting("output.format", LogLevel::Debug);
    if (vms.empty()) {
        return "No virtual machines found.";
    }

    size_t numWidth = to_string(vms.size()).size();
    size_t nameWidth = 4;    // "NAME"
    size_t statusWidth = 6;  // "STATUS"
    size_t osWidth = 2;      // "OS"

    for (const VmRecord& vm : vms) {
        nameWidth = max(nameWidth, vm.name.size());
        statusWidth = max(statusWidth, vm.localStatus.size());
        osWidth = max(osWidth, vm.osType.size());
    }

    string out;

    out += Format::padLeft("#", numWidth) + "  "
        + Format::padRight("NAME", nameWidth) + "  "
        + Format::padRight("STATUS", statusWidth) + "  "
        + Format::padLeft("vCPU", 4) + "  "
        + Format::padLeft("RAM(MB)", 7) + "  "
        + Format::padRight("OS", osWidth) + "  "
        + "UUID";

    out += "\n";

    out += string(numWidth, '-') + "  "
        + string(nameWidth, '-') + "  "
        + string(statusWidth, '-') + "  "
        + string(4, '-') + "  "
        + string(7, '-') + "  "
        + string(osWidth, '-') + "  "
        + string(36, '-');

    out += "\n";

    int started = 0;
    int off = 0;

    for (const VmRecord& vm : vms) {
        if (vm.localStatus == "started") {
            ++started;
        }
        else if (vm.localStatus == "off") {
            ++off;
        }

        out += Format::padLeft(to_string(vm.index), numWidth) + "  "
            + Format::padRight(vm.name, nameWidth) + "  "
            + Format::padRight(
                vm.localStatus.empty() ? "-" : vm.localStatus,
                statusWidth
            ) + "  "
            + Format::padLeft(to_string(vm.vcpu()), 4) + "  "
            + Format::padLeft(to_string(vm.memoryMb), 7) + "  "
            + Format::padRight(vm.osType, osWidth) + "  "
            + vm.uuid;

        out += "\n";
    }

    out += "\nTotal: " + to_string(vms.size()) + " VM(s)"
        + "  |  started: " + to_string(started)
        + "  |  off: " + to_string(off);

    return out;
}

}
