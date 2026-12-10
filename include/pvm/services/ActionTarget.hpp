#pragma once

#include <pvm/sbell/SbellClient.hpp>
#include <pvm/core/IdentifierResolver.hpp>

#include <string>
#include <vector>

namespace pvm {

// One family of power-actionable objects: the message metadata plus the
// resolvable items.
struct PowerFamily {
    std::string noun;          // "VM" / "Desktop" / "Template"
    std::string listCommand;   // "vms" / "vdis" / "vdi template"
    std::string emptyMessage;  // "No virtual machines found."
    std::vector<Identifiable> items;
};

// The object a power action resolved to.
struct PowerTarget {
    std::string noun;
    int number = 0;
    std::string name;
    std::string uuid;
};

// Decides WHICH object a power action targets.
//
//   - row numbers and names resolve within the command's own family
//     only — scoped and predictable, no cross-family collisions;
//   - UUID-shaped ids resolve globally: the caller's family first, then
//     the other families (uuids are unique across them), so
//     `vm stop <desktop-uuid>` works — and so does the reverse.
//
// The other families are only fetched when the id actually needs the
// global search, so number/name actions stay one query like before.
class ActionTargetResolver {
public:
    // True when the cross-family uuid search is needed for 'id'.
    static bool usesGlobalSearch(const std::string& id);

    // Fetches the families the caller does not already have, for the
    // global uuid search. A failed VM or desktop query surfaces as
    // failureRaw — pass it through so CliApp can react (login hint).
    // The template family is best effort: a failed template query just
    // leaves the family out.
    struct FamilyFetch {
        std::vector<PowerFamily> families;
        std::string failureRaw;
    };

    static FamilyFetch fetchOtherFamilies(
        SbellClient& client,
        const std::string& excludeNoun
    );

    // Resolves 'id' to a target: global uuid search when
    // usesGlobalSearch(id) (own family first, then 'others'), otherwise
    // the scoped resolve() within 'own' — which is also the fallback
    // for a uuid-shaped id that matched no uuid anywhere, so names that
    // happen to look like uuids keep working and errors stay
    // family-specific. Throws std::runtime_error when nothing matches.
    static PowerTarget resolve(
        const PowerFamily& own,
        const std::vector<PowerFamily>& others,
        const std::string& id
    );
};

}
