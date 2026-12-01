#pragma once

#include <string>
#include <vector>

using namespace std;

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
    static string sub(const string& xml, const string& tag, size_t from = 0);

    // sub() with CDATA markers stripped and surrounding whitespace trimmed.
    static string text(const string& xml, const string& tag, size_t from = 0);

    // Position right after the first <tag>...</tag> (for chained scoping),
    // or string::npos when the tag is not found.
    static size_t after(const string& xml, const string& tag, size_t from = 0);

    // Every non-overlapping inner block between openTag and closeTag,
    // e.g. blocks(s, "<disk>", "</disk>").
    static vector<string> blocks(
        const string& xml,
        const string& openTag,
        const string& closeTag
    );

    // "<![CDATA[x]]>" -> "x"; anything else is returned trimmed.
    static string stripCdata(const string& value);

    // Removes leading/trailing ASCII whitespace.
    static string trim(const string& value);
};
