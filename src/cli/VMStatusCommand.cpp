#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/VMStatusCommand.hpp>

#include <pvm/core/Format.hpp>

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

string VMStatusCommand::execute() {
    string xml = ObjectsQuery::fetch(client);

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!SbellClient::isSuccess(xml)) {
        throw BackendFailure(xml);
    }

    return format(ObjectsQuery::parseVms(xml, client.inventory()));
}

string VMStatusCommand::format(const vector<VmRecord>& vms) {
    LogSpan formatting("output.format", LogLevel::Debug);
    if (vms.empty()) {
        return "No virtual machines found.";
    }

    size_t numWidth = to_string(vms.size()).size();
    size_t nameWidth = 4;    // "NAME"
    size_t statusWidth = 6;  // "STATUS"
    size_t hostWidth = 4;    // "HOST"

    for (const VmRecord& vm : vms) {
        nameWidth = max(nameWidth, vm.name.size());
        statusWidth = max(statusWidth, vm.localStatus.size());
        hostWidth = max(hostWidth, vm.host.size());
    }

    string out;

    out += Format::padLeft("#", numWidth) + "  "
        + Format::padRight("NAME", nameWidth) + "  "
        + Format::padRight("STATUS", statusWidth) + "  "
        + Format::padRight("HOST", hostWidth) + "  "
        + Format::padLeft("CPU%", 7) + "  "
        + Format::padLeft("MEM(MiB)", 8) + "  "
        + "UUID";

    out += "\n";

    out += string(numWidth, '-') + "  "
        + string(nameWidth, '-') + "  "
        + string(statusWidth, '-') + "  "
        + string(hostWidth, '-') + "  "
        + string(7, '-') + "  "
        + string(8, '-') + "  "
        + string(36, '-');

    out += "\n";

    int started = 0;

    for (const VmRecord& vm : vms) {
        if (vm.localStatus == "started") {
            ++started;
        }

        ostringstream cpu;
        cpu << fixed << setprecision(2) << vm.cpuUsage;

        out += Format::padLeft(to_string(vm.index), numWidth) + "  "
            + Format::padRight(vm.name, nameWidth) + "  "
            + Format::padRight(
                vm.localStatus.empty() ? "-" : vm.localStatus,
                statusWidth
            ) + "  "
            + Format::padRight(vm.host.empty() ? "-" : vm.host, hostWidth) + "  "
            + Format::padLeft(cpu.str(), 7) + "  "
            + Format::padLeft(
                to_string(vm.memUsageBytes / (1024 * 1024)),
                8
            ) + "  "
            + vm.uuid;

        out += "\n";
    }

    out += "\nRunning: " + to_string(started)
        + "  |  Total: " + to_string(vms.size());

    return out;
}

}
