#pragma once

#include <string>
#include <vector>

namespace pvm {

// Minimal, dependency-free helpers for the XML that sbell returns.
//
// Deliberately not a full XML parser: sbell answers are simple tag trees
// without attributes, so a few find()-based primitives are enough — and they
// keep the project free of external libraries (see CMakeLists.txt).
//
// Scoping rule of thumb: when the same tag exists at several depths
// (<name> of a VM vs. of a disk), either take the first occurrence (top-level
// fields come first in sbell's output) or chain position-based lookups
// with after()/sub().
class Xml {
public:
    // Raw inner content of the first <tag>...</tag> found at or after 'from'.
    // Returns "" when the tag is missing, self-closing (<tag/>) or
    // has no closing tag.
    static std::string sub(const std::string& xml, const std::string& tag, std::size_t from = 0);

    // sub() with CDATA markers stripped and surrounding whitespace trimmed.
    static std::string text(const std::string& xml, const std::string& tag, std::size_t from = 0);

    // Position right after the first <tag>...</tag> (for chained scoping),
    // or std::string::npos when the tag is not found.
    static std::size_t after(const std::string& xml, const std::string& tag, std::size_t from = 0);

    // Every non-overlapping inner block between openTag and closeTag,
    // e.g. blocks(s, "<disk>", "</disk>").
    static std::vector<std::string> blocks(
        const std::string& xml,
        const std::string& openTag,
        const std::string& closeTag
    );

    // <![CDATA[x]]> -> "x"; anything else is returned trimmed.
    static std::string stripCdata(const std::string& value);

    // Removes leading/trailing ASCII whitespace.
    static std::string trim(const std::string& value);

    // Escapes the five XML special characters (& first) so user input
    // can be embedded into a params document without breaking it.
    static std::string escape(const std::string& value);
};

}
