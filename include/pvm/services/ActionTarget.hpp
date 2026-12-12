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
    // Brief:
    // Checks whether an identifier requires a cross-family UUID search.
    //
    // Algorithm:
    // 1. Returns true when the id is not a row number AND looks like a UUID.
    // 2. Returns false otherwise.
    //
    // Parameters:
    // - id: The identifier string to check.
    //
    // Returns:
    // - true when a global UUID search across families is needed.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - IdentifierResolver::isRowNumber(), IdentifierResolver::looksLikeUuid().
    // True when the cross-family uuid search is needed for 'id'.
    static bool usesGlobalSearch(const std::string& id);

    // Brief:
    // Fetches the object families not owned by the caller, for global UUID search.
    //
    // Algorithm:
    // 1. If excludeNoun is not "VM", fetches VMs via ObjectsQuery::fetch().
    //    - If the VM query fails, stores the raw payload in failureRaw and returns.
    // 2. If excludeNoun is not "Desktop", fetches all desktops via VdiQuery::fetchAllDesktops().
    //    - If the desktop query fails, stores the raw payload in failureRaw and returns.
    // 3. If excludeNoun is not "Template", fetches templates via VdiQuery::fetchTemplates().
    //    - Template failures are best-effort: logs a warning and skips the family.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    // - excludeNoun: The noun of the caller's own family ("VM", "Desktop", or "Template"), which is excluded from fetching.
    //
    // Returns:
    // - A FamilyFetch containing the fetched families and an optional raw failure payload.
    //
    // Errors:
    // - May throw SessionExpired or BackendFailure from SbellClient or ObjectsQuery/VdiQuery calls.
    //
    // Side Effects:
    // - Sends queries to sbell for VM, desktop, and/or template families.
    // - Logs a warning event when template search is skipped.
    //
    // Dependencies:
    // - ObjectsQuery::fetch(), VdiQuery::fetchAllDesktops(), VdiQuery::fetchTemplates().
    // - SbellClient::isSuccess(), SbellClient::inventory().
    // - vmFamilyFromXml(), desktopFamilyFromRecords(), templateFamilyFromRecords().
    // Fetches the families the caller does not already have, for the
    // global uuid search. A failed VM or desktop query surfaces as
    // failureRaw — pass it through so the user sees the raw answer.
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

    // Brief:
    // Resolves an identifier to a PowerTarget.
    //
    // Algorithm:
    // 1. When the id uses global search (is UUID-shaped):
    //    a. Tries UUID matching within the own family first.
    //    b. Then tries UUID matching within each of the other families.
    //    c. If no UUID matched anywhere, falls through to scoped resolve().
    // 2. Otherwise (or as fallback), calls IdentifierResolver::resolve() scoped within the own family.
    //    - This also handles row numbers, exact names, and case-insensitive names.
    //    - It is also the fallback for UUID-shaped ids that matched no UUID anywhere.
    // 3. Builds and returns a PowerTarget from the matched item.
    //
    // Parameters:
    // - own: The caller's own object family with its items.
    // - others: The other object families (only populated when global search is needed).
    // - id: The user-supplied identifier.
    //
    // Returns:
    // - A PowerTarget with noun, number, name, and uuid.
    //
    // Errors:
    // - Throws std::runtime_error when nothing matches (from IdentifierResolver::resolve).
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - ActionTargetResolver::usesGlobalSearch(), IdentifierResolver::matchUuid(),
    //   IdentifierResolver::resolve(), makeTarget().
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
