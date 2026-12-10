#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vm info <number|uuid|name>` — full detail view of a single VM.
//
// The identifier resolves in this order:
//   1. row number from `vms` / `vm status` (interactive use)
//   2. full UUID, or a prefix of at least 8 characters (scripts)
//   3. exact name, then case-insensitive name
// Ambiguous matches throw with the list of candidates instead of guessing.
//
// The same resolve() is reused by the power actions (VMActionCommand).
class VMInfoCommand : public BaseCommand {
public:
    VMInfoCommand(SbellClient& client, const std::string& id);

    std::string execute() override;

    // Resolves user input to an index into 'vms'.
    // Throws std::runtime_error with a helpful message when nothing matches
    // or the identifier is ambiguous.
    static int resolve(const std::vector<VmRecord>& vms, const std::string& id);

    // Pure formatter (static so tests can drive it without sbell).
    static std::string formatDetail(const VmRecord& vm);

private:
    std::string id;
};

}
