#pragma once

#include "BaseCommand.hpp"
#include "ObjectsQuery.hpp"

#include <string>
#include <vector>

using namespace std;

// `vm-info <number|uuid|name>` — full detail view of a single VM.
//
// The identifier resolves in this order:
//   1. row number from `vms` / `vm-status` (interactive use)
//   2. full UUID, or a prefix of at least 8 characters (scripts)
//   3. exact name, then case-insensitive name
// Ambiguous matches throw with the list of candidates instead of guessing.
class VMInfoCommand : public BaseCommand {
public:
    VMInfoCommand(SbellClient& client, const vector<string>& args);

    string execute() override;

    // Resolves user input to an index into 'vms'.
    // Throws runtime_error with a helpful message when nothing matches
    // or the identifier is ambiguous.
    static int resolve(const vector<VmRecord>& vms, const string& id);

    // Pure formatter (static so tests can drive it without sbell).
    static string formatDetail(const VmRecord& vm);

private:
    vector<string> args; // args[0] == "vm-info", args[1] == identifier
};
