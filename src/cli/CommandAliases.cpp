#include <pvm/cli/CommandAliases.hpp>
using namespace std;

namespace pvm {

namespace {

struct Alias {
    vector<string> from;
    vector<string> to;
};

// The whole alias table. Add new shortcuts here.
const vector<Alias> kAliases = {
    { {"vm-status"}, {"vm", "status"} },
    { {"vm-info"},   {"vm", "info"} },
};

}

vector<string> CommandAliases::names() {
    vector<string> result;
    for (const auto& alias : kAliases) result.push_back(alias.from.front());
    return result;
}

vector<string> CommandAliases::expand(const vector<string>& args) {
    if (args.empty()) {
        return args;
    }

    for (const Alias& alias : kAliases) {
        if (args.size() < alias.from.size()) {
            continue;
        }

        bool matches = true;

        for (size_t i = 0; i < alias.from.size(); ++i) {
            if (args[i] != alias.from[i]) {
                matches = false;

                break;
            }
        }

        if (!matches) {
            continue;
        }

        // Canonical tokens first, then whatever followed the alias.
        vector<string> expanded = alias.to;

        for (size_t i = alias.from.size(); i < args.size(); ++i) {
            expanded.push_back(args[i]);
        }

        return expanded;
    }

    return args;
}

}
