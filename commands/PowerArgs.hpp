#pragma once

#include <string>
#include <vector>

using namespace std;

// The "<id> [--yes]" tail of a power action, shared by `vm` and `vdi`.
struct PowerArgs {
    string id;              // the VM / desktop identifier
    bool assumeYes = false; // --yes / -y was given
};

// Validates the tail arguments of a power action.
// Throws runtime_error(usage) on unknown flags, more than one identifier
// and — with missingIdUsage — on a missing identifier.
class PowerArgsParser {
public:
    // 'first' is the index of the first tail argument (args[0] is the
    // command name, args[1] the action), usually 2.
    static PowerArgs parse(
        const vector<string>& args,
        size_t first,
        const string& usage,
        const string& missingIdUsage
    );
};