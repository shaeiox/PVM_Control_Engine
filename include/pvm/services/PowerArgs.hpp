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
    // Brief:
    // Parses the tail arguments of a power action into an identifier and optional --yes flag.
    //
    // Algorithm:
    // 1. Iterates over arguments starting at index 'first'.
    // 2. When an argument is "--yes" or "-y", sets assumeYes = true.
    // 3. When an argument starts with "-" but is not --yes/-y, throws with the usage message.
    // 4. When no identifier has been stored yet, stores the argument as the id.
    // 5. When an identifier is already stored and another non-flag argument appears, throws with the usage message.
    // 6. After the loop, if no id was stored, throws with missingIdUsage.
    //
    // Parameters:
    // - args: The full argument list (args[0] is the command name).
    // - first: The index of the first tail argument to parse (usually 2).
    // - usage: The usage message thrown on unknown flags or multiple identifiers.
    // - missingIdUsage: The usage message thrown when no identifier is given.
    //
    // Returns:
    // - A PowerArgs struct with the id and assumeYes flag.
    //
    // Errors:
    // - Throws std::runtime_error with 'usage' on unknown flags or more than one identifier.
    // - Throws std::runtime_error with 'missingIdUsage' when no identifier is provided.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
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
