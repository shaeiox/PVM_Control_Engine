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
    // Replaces a leading alias with its canonical tokens.
    // E.g. {"vm-status"} -> {"vm", "status"}; anything else is unchanged.
    static std::vector<std::string> names();
    static std::vector<std::string> expand(const std::vector<std::string>& args);
};

}
