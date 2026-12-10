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
    // Either the parsed records or the raw failure payload (UnAuthorized
    // / error) to pass through untouched so CliApp can react.
    struct DesktopList {
        std::vector<DesktopRecord> records;
        std::string failureRaw;
    };

    // Desktop families in listing order. The lite type is the verified
    // one; the app/clone/link strings follow the same naming pattern but
    // are UNVERIFIED placeholders — a wrong string simply yields zero
    // records. Fixing the table here is the single change point.
    static const std::vector<std::string>& desktopTypes();

    // The template family type (single change point for the string).
    static const std::string& templateType();

    // Runs the query for one type and returns sbell's raw response.
    static std::string fetch(SbellClient& client, const std::string& type);

    // True when the response carries <status>success</status>.
    static bool isSuccess(const std::string& xml);

    // All desktop families merged and renumbered 1..N. A failed query on
    // the verified (first) type surfaces as failureRaw; failures on
    // unverified placeholder types are skipped best-effort.
    static DesktopList fetchAllDesktops(SbellClient& client);

    // The template family (pvm_desktop_template).
    static DesktopList fetchTemplates(SbellClient& client);

    // Flattens every <pvm_desktop_obj> into a DesktopRecord, numbered in
    // response order (fetchAllDesktops renumbers the merged list).
    static std::vector<DesktopRecord> parseDesktops(const std::string& xml);
};

}
