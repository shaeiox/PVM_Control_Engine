#pragma once

#include <pvm/core/DesktopRecord.hpp>
#include <pvm/sbell/SbellClient.hpp>

#include <string>
#include <vector>

namespace pvm {

// The sbell queries behind the `vdis` / `vdi` commands.
//
// Desktops are listed through the same `sbell user objects` endpoint as
// VMs, filtered by object type. fetchAllDesktops() walks the type table
// in desktopTypes() and merges the families into ONE numbered list —
// that numbering is shared by `vdis`, `vdi status`, the template counts
// and `vdi <action>`, so row numbers always agree with what the user saw.
class VdiQuery {
public:
    // Either the parsed records or the raw failure payload: error
    // payloads pass through untouched so the user sees exactly what
    // sbell said (an expired session throws SessionExpired from
    // SbellClient before this point).
    struct DesktopList {
        std::vector<DesktopRecord> records;
        std::string failureRaw;
        bool complete = true; // False for a failure or skipped optional family.
    };

    struct Inventory {
        DesktopList desktops;
        DesktopList templates;
    };

    // Six read-only queries in one bounded scheduling batch, not a combined
    // server query. Families/records retain their historical numbering order.
    static Inventory fetchInventory(SbellClient& client);

    struct FamilyQuery {
        std::string type;
        bool required;
    };
    // Ordering controls row numbers only. Requirement is explicit metadata.
    static const std::vector<FamilyQuery>& desktopFamilies();
    static const std::vector<std::string>& desktopTypes();

    // Response merge boundary (no backend calls), also used for policy/reordering tests.
    // Structural/identity corruption always throws, even for optional families.
    static DesktopList parseDesktopResponses(const std::vector<FamilyQuery>& families,
                                             const std::vector<std::string>& responses);

    // The template family type (single change point for the string).
    static const std::string& templateType();

    // Runs the query for one type and returns sbell's raw response.
    static std::string fetch(SbellClient& client, const std::string& type);

    // All desktop families merged and renumbered 1..N. A required family's
    // application-level failure surfaces as failureRaw; optional failures are
    // skipped with complete=false. Transport/auth/corrupt XML failures throw.
    static DesktopList fetchAllDesktops(SbellClient& client);

    // The template family (pvm_desktop_template).
    static DesktopList fetchTemplates(SbellClient& client);

    // Flattens every <pvm_desktop_obj> into a DesktopRecord, numbered in
    // response order (fetchAllDesktops renumbers the merged list).
    static std::vector<DesktopRecord> parseDesktops(const std::string& xml,
                                                    const std::string& familyType = "");
};

}
