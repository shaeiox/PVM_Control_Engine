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
    // Brief:
    // Holds the result of a desktop inventory query: parsed records, an optional
    // raw failure payload, and a completeness flag.
    struct DesktopList {
        std::vector<DesktopRecord> records;
        std::string failureRaw;
        bool complete = true; // False for a failure or skipped optional family.
    };

    // Brief:
    // Holds desktop and template inventory results together.
    struct Inventory {
        DesktopList desktops;
        DesktopList templates;
    };

    // Brief:
    // Describes one desktop family query: the object type and whether it is required.
    struct FamilyQuery {
        std::string type;
        bool required;
    };

    // Brief:
    // Runs six read-only queries in one bounded scheduling batch and returns merged results.
    //
    // Algorithm:
    // 1. Builds the list of desktop types from desktopTypes() plus the template type.
    // 2. Sends all queries concurrently via SbellClient::queryObjects().
    // 3. Splits responses: desktop family responses and the last one (template).
    // 4. Parses desktop responses via parseDesktopResponses().
    // 5. Parses the template response via parseTemplates().
    // 6. If an inventory sink is attached, publishes desktops and templates when they have no failure.
    // 7. Returns the combined Inventory.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    //
    // Returns:
    // - An Inventory containing DesktopList results for desktops and templates.
    //
    // Errors:
    // - May throw SessionExpired or BackendFailure from SbellClient::queryObjects().
    //
    // Side Effects:
    // - Sends multiple concurrent queries to sbell.
    // - Updates the inventory sink when available and there are no failures.
    //
    // Dependencies:
    // - SbellClient::queryObjects(), desktopTypes(), templateType(),
    //   parseDesktopResponses(), parseTemplates().
    // Six read-only queries in one bounded scheduling batch, not a combined
    // server query. Families/records retain their historical numbering order.
    static Inventory fetchInventory(SbellClient& client);

    // Brief:
    // Returns the ordered list of desktop family queries.
    //
    // Algorithm:
    // 1. Returns a static list of FamilyQuery entries: base Desktop (required),
    //    lite, app, clone, link (all optional).
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the static vector of FamilyQuery.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - sbell::kTypeDesktop, sbell::kTypeDesktopLite, sbell::kTypeDesktopApp,
    //   sbell::kTypeDesktopClone, sbell::kTypeDesktopLink.
    // Ordering controls row numbers only. Requirement is explicit metadata.
    static const std::vector<FamilyQuery>& desktopFamilies();

    // Brief:
    // Returns the list of desktop type strings derived from desktopFamilies().
    //
    // Algorithm:
    // 1. Builds a vector of type strings from the desktopFamilies() list.
    // 2. Returns a const reference to the static vector.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the static vector of type strings.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - desktopFamilies().
    static const std::vector<std::string>& desktopTypes();

    // Brief:
    // Merges desktop family responses into a single DesktopList.
    //
    // Algorithm:
    // 1. Throws InventoryParseError if families and responses have different sizes.
    // 2. For each family/response pair:
    //    a. Parses the response via parseDesktops().
    //    b. Appends parsed records to the result.
    //    c. On InventoryParseError, rethrows (structural corruption is never optional).
    //    d. On BackendFailure: marks complete=false. If the family is required, clears records,
    //       stores the raw response in failureRaw, and returns. If optional, logs a warning and skips.
    // 3. Renumbers all records 1..N in response order.
    //
    // Parameters:
    // - families: The list of family queries.
    // - responses: The corresponding raw XML responses from sbell.
    //
    // Returns:
    // - A DesktopList with merged records, failureRaw (if any), and complete flag.
    //
    // Errors:
    // - Throws InventoryParseError when response count mismatches families, or on structural/identity corruption.
    //
    // Side Effects:
    // - Logs a warning event when an optional family is skipped.
    //
    // Dependencies:
    // - parseDesktops(), Error::inventoryResponseCountMismatch(),
    //   Logger::instance().
    // Response merge boundary (no backend calls), also used for policy/reordering tests.
    // Structural/identity corruption always throws, even for optional families.
    static DesktopList parseDesktopResponses(const std::vector<FamilyQuery>& families,
                                             const std::vector<std::string>& responses);

    // Brief:
    // Returns the template family type string.
    //
    // Algorithm:
    // 1. Returns a static string equal to sbell::kTypeTemplate.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the template type string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - sbell::kTypeTemplate.
    // The template family type (single change point for the string).
    static const std::string& templateType();

    // Brief:
    // Runs the sbell query for a single object type and returns the raw response.
    //
    // Algorithm:
    // 1. Calls client.queryObjects({type}) and returns the first response.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    // - type: The object type string to query.
    //
    // Returns:
    // - The raw XML response string from sbell.
    //
    // Errors:
    // - May throw SessionExpired or BackendFailure from SbellClient::queryObjects().
    //
    // Side Effects:
    // - Sends a query to sbell.
    //
    // Dependencies:
    // - SbellClient::queryObjects().
    // Runs the query for one type and returns sbell's raw response.
    static std::string fetch(SbellClient& client, const std::string& type);

    // Brief:
    // Fetches all desktop families, merges and renumbers them into one list.
    //
    // Algorithm:
    // 1. Calls parseDesktopResponses() with desktopFamilies() and the responses from queryObjects(desktopTypes()).
    // 2. If an inventory sink is attached and there is no failure, publishes the desktop records.
    // 3. Finishes the log span with success, partial_failure, or failed.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    //
    // Returns:
    // - A DesktopList with all desktop records merged and renumbered 1..N.
    //
    // Errors:
    // - A required family's application-level failure surfaces as failureRaw.
    // - Transport/auth/corrupt XML failures throw.
    //
    // Side Effects:
    // - Sends concurrent queries to sbell.
    // - Updates the inventory sink when available.
    //
    // Dependencies:
    // - desktopFamilies(), desktopTypes(), parseDesktopResponses(),
    //   SbellClient::queryObjects(), SbellClient::inventory().
    // All desktop families merged and renumbered 1..N. A required family's
    // application-level failure surfaces as failureRaw; optional failures are
    // skipped with complete=false. Transport/auth/corrupt XML failures throw.
    static DesktopList fetchAllDesktops(SbellClient& client);

    // Brief:
    // Fetches only the desktop template family.
    //
    // Algorithm:
    // 1. Calls fetch(client, templateType()) to get the raw template XML.
    // 2. Parses it via parseTemplates().
    // 3. If an inventory sink is attached and there is no failure, publishes the template records.
    //
    // Parameters:
    // - client: The SbellClient used to talk to sbell.
    //
    // Returns:
    // - A DesktopList with template records.
    //
    // Errors:
    // - May throw InventoryParseError on structural corruption.
    // - BackendFailure is captured as failureRaw (does not throw).
    //
    // Side Effects:
    // - Sends a query to sbell.
    // - Updates the inventory sink when available.
    //
    // Dependencies:
    // - fetch(), templateType(), parseTemplates(), SbellClient::inventory().
    // The template family (pvm_desktop_template).
    static DesktopList fetchTemplates(SbellClient& client);

    // Brief:
    // Flattens every <pvm_desktop_obj> in an XML response into DesktopRecord objects.
    //
    // Algorithm:
    // 1. Validates the XML via InventoryXml::read() for "pvm_desktop_obj".
    // 2. Throws BackendFailure if the response was not successful.
    // 3. For each object block:
    //    a. Assigns an incremental index.
    //    b. Stores the raw block XML.
    //    c. Extracts uuid and name via InventoryXml::identity().
    //    d. Extracts type (skipping the xobj_clist "weak" type by searching after <name>).
    //    e. Extracts objStatus, description, isEnabled, haEnabled, created, modified,
    //       createMode, computerName.
    //    f. Extracts ownership fields: userUuid, templateUuid, versionVkey.
    //    g. Extracts zone info from <parent_info><parent_id> and <group_version><version>.
    //    h. Extracts session policies: timeout, timeout_action, download_limit, upload_limit,
    //       use_time_limit, download, upload, use_time.
    //    i. Extracts ldap info: ldap_has_join.
    //    j. Iterates <xobj_connection> blocks: "perm" -> userName, "parent" -> zoneName,
    //       "vnet-vm"/"run-time" -> runtimeAttachments.
    //    k. Extracts VM block: baseUuid, localStatus.
    //    l. Extracts OS block: osType, osVersion, osArch.
    //    m. Extracts hardware: machineType, socket, core, thread, memoryMb.
    //    n. Extracts console: type, port, bind_address, password_enable, broker_active.
    //    o. Extracts cluster: autoStart, alwaysOn, clusterHost, clusterStatus, qemuVersion, activeTask.
    //    p. Extracts live usage: cpuUsage, memUsageBytes.
    //    q. Extracts quota: duration_on quota and quota_type.
    // 4. Returns the list of DesktopRecord objects.
    //
    // Parameters:
    // - xml: The raw XML response from sbell.
    // - familyType: The object type string (optional, used for logging).
    //
    // Returns:
    // - A vector of DesktopRecord objects.
    //
    // Errors:
    // - Throws BackendFailure when the XML response is not successful.
    // - May throw InventoryParseError on structural corruption.
    //
    // Side Effects:
    // - None (does not modify external state; inventory updates are done by callers).
    //
    // Dependencies:
    // - InventoryXml::read(), InventoryXml::identity(), Xml::sub(), Xml::after(),
    //   Xml::text(), Xml::blocks(), Xml::stripCdata(), Xml::trim(), Xml::escape(),
    //   Convert::toInt(), Convert::toLongLong(), Convert::toDouble(),
    //   VdiQuery::templateType().
    // Flattens every <pvm_desktop_obj> into a DesktopRecord, numbered in
    // response order (fetchAllDesktops renumbers the merged list).
    static std::vector<DesktopRecord> parseDesktops(const std::string& xml,
                                                    const std::string& familyType = "");
};

}
