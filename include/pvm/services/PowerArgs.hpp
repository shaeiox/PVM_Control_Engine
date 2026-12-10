#pragma once

#include <string>
#include <vector>

namespace pvm {

// The "<id> [--yes]" tail of a power action, shared by `vm` and `vdi`.
struct PowerArgs {
    std::string id;              // the VM / desktop identifier
    bool assumeYes = false; // --yes / -y was given
};

// Validates the tail arguments of a power action.
// Throws std::runtime_error(usage) on unknown flags, more than one identifier
// and — with missingIdUsage — on a missing identifier.
class PowerArgsParser {
public:
    // 'first' is the index of the first tail argument (args[0] is the
    // command name, args[1] the action), usually 2.
    static PowerArgs parse(
        const std::vector<std::string>& args,
        std::size_t first,
        const std::string& usage,
        const std::string& missingIdUsage
    );
};

}
