// Offline smoke test for the VM / cluster parsers.
//
// Feeds a saved `sbell user objects` response through the same static
// parse/format functions the commands use, so the pipeline can be verified
// without a live sbell session.
//
// Usage: parse-smoke <exported-response.xml>

#include "../commands/ClusterCommand.hpp"
#include "../commands/ListVMsCommand.hpp"
#include "../commands/ObjectsQuery.hpp"
#include "../commands/VMInfoCommand.hpp"
#include "../commands/VMStatusCommand.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

int fail(const string& message) {
    cerr << "FAIL: " << message << endl;

    return 1;
}

}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: parse-smoke <exported-response.xml>" << endl;

        return 2;
    }

    ifstream input(argv[1]);

    if (!input) {
        return fail(string("cannot open ") + argv[1]);
    }

    stringstream buffer;
    buffer << input.rdbuf();

    const string xml = buffer.str();

    if (!ObjectsQuery::isSuccess(xml)) {
        return fail("response is not a success payload");
    }

    vector<VmRecord> vms = ObjectsQuery::parseVms(xml);

    if (vms.empty()) {
        return fail("no VMs parsed");
    }

    cout << ListVMsCommand::format(vms) << endl << endl;
    cout << VMStatusCommand::format(vms) << endl << endl;

    try {
        // Resolve by row number.
        int byNumber = VMInfoCommand::resolve(vms, "1");

        if (byNumber != 0) {
            return fail("'1' should resolve to index 0");
        }

        cout << VMInfoCommand::formatDetail(vms[byNumber]) << endl << endl;

        // Resolve by name and by UUID must agree.
        int byName = VMInfoCommand::resolve(vms, "Oracle");
        int byUuid = VMInfoCommand::resolve(vms, vms[byName].uuid);

        if (byName != byUuid) {
            return fail("name/uuid resolution mismatch");
        }

        // UUID prefix (>= 8 chars).
        int byPrefix = VMInfoCommand::resolve(
            vms,
            vms[byName].uuid.substr(0, 8)
        );

        if (byPrefix != byName) {
            return fail("uuid prefix resolution mismatch");
        }

        // Case-insensitive name.
        int byLowerName = VMInfoCommand::resolve(vms, "oracle");

        if (byLowerName != byName) {
            return fail("case-insensitive name resolution mismatch");
        }

        // Edge case: VM with an empty <disk_list/>.
        int emptyDisks = VMInfoCommand::resolve(vms, "cal-market");

        cout << VMInfoCommand::formatDetail(vms[emptyDisks]) << endl << endl;

        // A running VM shows live usage.
        const VmRecord* running = nullptr;

        for (const VmRecord& vm : vms) {
            if (vm.localStatus == "started") {
                running = &vm;
                break;
            }
        }

        if (running == nullptr) {
            return fail("expected at least one started VM in the sample");
        }

        cout << VMInfoCommand::formatDetail(*running) << endl << endl;

        // Unknown identifier must throw.
        bool threw = false;

        try {
            VMInfoCommand::resolve(vms, "does-not-exist");
        }
        catch (const exception&) {
            threw = true;
        }

        if (!threw) {
            return fail("unknown identifier did not throw");
        }

        // Out-of-range number must throw.
        threw = false;

        try {
            VMInfoCommand::resolve(
                vms,
                to_string(vms.size() + 1)
            );
        }
        catch (const exception&) {
            threw = true;
        }

        if (!threw) {
            return fail("out-of-range number did not throw");
        }
    }
    catch (const exception& e) {
        return fail(string("resolve/formatDetail: ") + e.what());
    }

    ClusterNode node;

    if (!ClusterCommand::parseConfig(xml, node)) {
        return fail("<sball-config> not found");
    }

    cout << ClusterCommand::format(node) << endl;

    int started = 0;

    for (const VmRecord& vm : vms) {
        if (vm.localStatus == "started") {
            ++started;
        }
    }

    cout << "\nOK: parsed " << vms.size()
        << " VM(s), " << started << " started." << endl;

    return 0;
}
