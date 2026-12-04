#pragma once

#include <string>
#include <vector>

using namespace std;

// One resolvable object (a VM or a desktop/template): everything the
// identifier matching needs, decoupled from VmRecord/DesktopRecord.
struct Identifiable {
    int number = 0;     // 1-based row number in its list
    string name;
    string uuid;
};

// Resolves user input ("5", a full/short UUID, a name) to an index into
// a list of records. Shared by the VM and VDI commands so both accept
// exactly the same identifiers.
//
// Matching order:
//   1. row number
//   2. full UUID, then a UUID prefix of at least 8 characters
//   3. exact name, then case-insensitive name
// Ambiguous matches throw with the list of candidates instead of
// guessing; error messages name the family via 'noun' and hint the
// listing command via 'listCommand'.
class IdentifierResolver {
public:
    // Returns an index into 'items'. Throws runtime_error with a helpful
    // message when the list is empty (emptyListMessage), the identifier
    // is ambiguous, a number is out of range, or nothing matches.
    static int resolve(
        const vector<Identifiable>& items,
        const string& id,
        const string& noun,            // "VM" / "Desktop"
        const string& listCommand,     // "vms" / "vdis"
        const string& emptyListMessage // e.g. "No virtual machines found."
    );
};