#pragma once

#include <string>
#include <vector>

namespace pvm {

// Shortcuts for command tokens, applied by CliApp before dispatch.
//
// An alias is just one row of the table in CommandAliases.cpp: the tokens
// the user typed ('from') and the canonical tokens they expand to ('to').
// Adding a shortcut is a single line there.
//
// Aliases are intentionally invisible to help / 'commands': the documented
// interface stays the canonical ones ('vm status', 'vm info', ...).
class CommandAliases {
public:
    // Brief:
    // Returns the list of alias source tokens.
    //
    // Algorithm:
    // 1. Iterates over the static alias table.
    // 2. Collects the first 'from' token of each alias.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A vector of alias source tokens.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static std::vector<std::string> names();

    // Brief:
    // Replaces a leading alias with its canonical tokens.
    //
    // Algorithm:
    // 1. Returns args unchanged when empty.
    // 2. Iterates over the static alias table.
    // 3. When the leading tokens of args match an alias's 'from' tokens:
    //    - Returns the alias's 'to' tokens followed by any remaining args.
    // 4. Returns args unchanged when no alias matches.
    //
    // Parameters:
    // - args: The argument words to check for aliases.
    //
    // Returns:
    // - The expanded argument words, or the original words when no alias matches.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // Replaces a leading alias with its canonical tokens.
    // E.g. {"vm-status"} -> {"vm", "status"}; anything else is unchanged.
    static std::vector<std::string> expand(const std::vector<std::string>& args);
};

}
