#pragma once
#include <string>
#include <vector>

namespace pvm {
// Validation boundary for the existing tag-only sbell inventory format, not a
// general XML parser. Reject unsupported/malformed structure before publishing
// records. Optional detail fields continue to use the existing Xml helpers.
class InventoryXml {
  public:
    struct Response {
        bool success = false;
        std::vector<std::string> objects;
    };
    struct Identity {
        std::string uuid, name;
    };
    static Response read(const std::string &xml, const std::string &objectTag);
    static Identity identity(const std::string &object);
};
} // namespace pvm
