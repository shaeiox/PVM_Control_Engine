#pragma once
#include <string>
#include <vector>

namespace pvm {
// Validation boundary for the existing tag-only sbell inventory format, not a
// general XML parser. Reject unsupported/malformed structure before publishing
// records. Optional detail fields continue to use the existing Xml helpers.
class InventoryXml {
  public:
    // Brief:
    // Holds the result of reading an inventory XML response.
    struct Response {
        bool success = false;          // Whether the <status> was "success".
        std::vector<std::string> objects;  // Inner XML of each matching object tag.
    };

    // Brief:
    // Holds the uuid and name extracted from an inventory object block.
    struct Identity {
        std::string uuid;
        std::string name;
    };

    // Brief:
    // Parses an sbell inventory XML response, validating structure and extracting object blocks.
    //
    // Algorithm:
    // 1. Detects whether the input is a fragment (starts with <status>) or a full document.
    // 2. Scans the XML using a bounded, tag-only scanner (no DTD, no entity expansion, no DOM).
    // 3. Finds exactly one <status> element at the top level; its value must be "success" or "error".
    // 4. Collects the inner XML of every element matching objectTag.
    // 5. Rejects nested objects of the same tag.
    // 6. Rejects unexpected pvm_*_obj elements that do not match objectTag.
    // 7. Returns the Response with success flag and collected object blocks.
    //
    // Parameters:
    // - xml: The raw XML response string from sbell.
    // - objectTag: The tag name of inventory objects (e.g. "pvm_vmm_obj" or "pvm_desktop_obj").
    //
    // Returns:
    // - A Response with success=true when <status> is "success", and the list of object blocks.
    //
    // Errors:
    // - Throws InventoryParseError on malformed XML, unexpected objects, wrong status count,
    //   or invalid structure.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - Xml::trim(), Error::invalidInventoryXml(), Error::unexpectedInventoryObject(),
    //   Error::invalidInventoryIdentity() (via identity()).
    static Response read(const std::string &xml, const std::string &objectTag);

    // Brief:
    // Extracts the uuid and name from an inventory object block.
    //
    // Algorithm:
    // 1. Scans the object block XML for top-level <uuid> and <name> elements only.
    // 2. Validates that exactly one of each exists.
    // 3. Validates: name is non-empty, uuid is non-empty, uuid length <= 128,
    //    uuid does not start with '-', and uuid looks like a UUID.
    // 4. Returns the Identity.
    //
    // Parameters:
    // - object: The inner XML of a single inventory object.
    //
    // Returns:
    // - An Identity with uuid and name.
    //
    // Errors:
    // - Throws InventoryParseError when uuid or name is missing, name is empty,
    //   uuid is invalid, or there are duplicates.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - IdentifierResolver::looksLikeUuid(), Error::invalidInventoryIdentity().
    static Identity identity(const std::string &object);
};
} // namespace pvm
