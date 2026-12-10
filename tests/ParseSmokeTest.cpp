// Offline smoke test for the VM / cluster parsers.
//
// Feeds a saved `sbell user objects` response through the same static
// parse/format functions the commands use, so the pipeline can be verified
// without a live sbell session.
//
// Usage: parse-smoke <exported-response.xml>

#include <pvm/cli/ClusterCommand.hpp>
#include <pvm/cli/ListVMsCommand.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>
#include <pvm/cli/VMInfoCommand.hpp>
#include <pvm/cli/VMStatusCommand.hpp>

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

    if (!pvm::ObjectsQuery::isSuccess(xml)) {
        return fail("response is not a success payload");
    }

    vector<pvm::VmRecord> vms = pvm::ObjectsQuery::parseVms(xml);

    if (vms.empty()) {
        return fail("no VMs parsed");
    }

    cout << pvm::ListVMsCommand::format(vms) << endl << endl;
    cout << pvm::VMStatusCommand::format(vms) << endl << endl;

    try {
        // Resolve by row number.
        int byNumber = pvm::VMInfoCommand::resolve(vms, "1");

        if (byNumber != 0) {
            return fail("'1' should resolve to index 0");
        }

        cout << pvm::VMInfoCommand::formatDetail(vms[byNumber]) << endl << endl;

        // Resolve by name and by UUID must agree.
        int byName = pvm::VMInfoCommand::resolve(vms, "Oracle");
        int byUuid = pvm::VMInfoCommand::resolve(vms, vms[byName].uuid);

        if (byName != byUuid) {
            return fail("name/uuid resolution mismatch");
        }

        // UUID prefix (>= 8 chars).
        int byPrefix = pvm::VMInfoCommand::resolve(
            vms,
            vms[byName].uuid.substr(0, 8)
        );

        if (byPrefix != byName) {
            return fail("uuid prefix resolution mismatch");
        }

        // Case-insensitive name.
        int byLowerName = pvm::VMInfoCommand::resolve(vms, "oracle");

        if (byLowerName != byName) {
            return fail("case-insensitive name resolution mismatch");
        }

        // Edge case: VM with an empty <disk_list/>.
        int emptyDisks = pvm::VMInfoCommand::resolve(vms, "cal-market");

        cout << pvm::VMInfoCommand::formatDetail(vms[emptyDisks]) << endl << endl;

        // A running VM shows live usage.
        const pvm::VmRecord* running = nullptr;

        for (const pvm::VmRecord& vm : vms) {
            if (vm.localStatus == "started") {
                running = &vm;
                break;
            }
        }

        if (running == nullptr) {
            return fail("expected at least one started VM in the sample");
        }

        cout << pvm::VMInfoCommand::formatDetail(*running) << endl << endl;

        // Unknown identifier must throw.
        bool threw = false;

        try {
            pvm::VMInfoCommand::resolve(vms, "does-not-exist");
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
            pvm::VMInfoCommand::resolve(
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

    pvm::ClusterNode node;

    if (!pvm::ClusterCommand::parseConfig(xml, node)) {
        return fail("<sball-config> not found");
    }

    cout << pvm::ClusterCommand::format(node) << endl;

    int started = 0;

    for (const pvm::VmRecord& vm : vms) {
        if (vm.localStatus == "started") {
            ++started;
        }
    }

    cout << "\nOK: parsed " << vms.size()
        << " VM(s), " << started << " started." << endl;

    return 0;
}
