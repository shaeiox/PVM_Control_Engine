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
    // Brief:
    // Extracts the raw inner content of the first <tag>...</tag> found at or after 'from'.
    //
    // Algorithm:
    // 1. Searches for the opening tag "<tag>" starting at position 'from'.
    // 2. Returns "" if the opening tag is not found.
    // 3. Searches for the closing tag "</tag>" after the opening tag.
    // 4. Returns "" if the closing tag is not found.
    // 5. Returns the substring between the two tags.
    //
    // Parameters:
    // - xml: The XML string to search.
    // - tag: The tag name to look for.
    // - from: The starting search position (default 0).
    //
    // Returns:
    // - The inner text of the first matching tag, or "" if the tag is missing,
    //   self-closing (<tag/>), or has no closing tag.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // Raw inner content of the first <tag>...</tag> found at or after 'from'.
    // Returns "" when the tag is missing, self-closing (<tag/>) or
    // has no closing tag.
    static std::string sub(const std::string& xml, const std::string& tag, std::size_t from = 0);

    // Brief:
    // Like sub() but strips CDATA markers and trims surrounding whitespace.
    //
    // Algorithm:
    // 1. Calls sub() to extract the raw inner content.
    // 2. Strips <![CDATA[...]]> markers if present.
    // 3. Trims leading and trailing whitespace.
    //
    // Parameters:
    // - xml: The XML string to search.
    // - tag: The tag name to look for.
    // - from: The starting search position (default 0).
    //
    // Returns:
    // - The trimmed text content of the first matching tag.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - Xml::sub(), Xml::stripCdata(), Xml::trim().
    static std::string text(const std::string& xml, const std::string& tag, std::size_t from = 0);

    // Brief:
    // Returns the position right after the first <tag>...</tag> for chained lookups.
    //
    // Algorithm:
    // 1. Searches for the opening tag "<tag>" starting at position 'from'.
    // 2. Returns std::string::npos if not found.
    // 3. Searches for the closing tag "</tag>" after the opening tag.
    // 4. Returns std::string::npos if not found.
    // 5. Returns the position immediately after the closing tag.
    //
    // Parameters:
    // - xml: The XML string to search.
    // - tag: The tag name to look for.
    // - from: The starting search position (default 0).
    //
    // Returns:
    // - Position after the closing tag, or std::string::npos when the tag is not found.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static std::size_t after(const std::string& xml, const std::string& tag, std::size_t from = 0);

    // Brief:
    // Extracts every non-overlapping inner block between openTag and closeTag.
    //
    // Algorithm:
    // 1. Repeatedly searches for openTag starting from the current position.
    // 2. For each openTag found, searches for the matching closeTag after it.
    // 3. Extracts the substring between them and adds it to the result vector.
    // 4. Continues searching after the closeTag until no more openTag is found.
    //
    // Parameters:
    // - xml: The XML string to search.
    // - openTag: The opening tag (e.g. "<disk>").
    // - closeTag: The closing tag (e.g. "</disk>").
    //
    // Returns:
    // - A vector of inner block strings.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // Every non-overlapping inner block between openTag and closeTag,
    // e.g. blocks(s, "<disk>", "</disk>").
    static std::vector<std::string> blocks(
        const std::string& xml,
        const std::string& openTag,
        const std::string& closeTag
    );

    // Brief:
    // Strips <![CDATA[...]]> markers from a value if present.
    //
    // Algorithm:
    // 1. Trims the value.
    // 2. If the trimmed value starts with "<![CDATA[" and ends with "]]>",
    //    and contains no intermediate "]]>", returns the content between the markers.
    // 3. Otherwise returns the trimmed value unchanged.
    //
    // Parameters:
    // - value: The string to process.
    //
    // Returns:
    // - The CDATA content without markers, or the trimmed value if not CDATA.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - Xml::trim().
    // <![CDATA[x]]> -> "x"; anything else is returned trimmed.
    static std::string stripCdata(const std::string& value);

    // Brief:
    // Removes leading and trailing ASCII whitespace.
    //
    // Algorithm:
    // 1. Advances a start index past leading spaces, tabs, newlines, and carriage returns.
    // 2. Retracts an end index past trailing spaces, tabs, newlines, and carriage returns.
    // 3. Returns the substring between start and end.
    //
    // Parameters:
    // - value: The string to trim.
    //
    // Returns:
    // - The trimmed string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // Removes leading/trailing ASCII whitespace.
    static std::string trim(const std::string& value);

    // Brief:
    // Escapes the five XML special characters so user input can be embedded in XML.
    //
    // Algorithm:
    // 1. Iterates over each character of the input.
    // 2. Replaces & with &amp;, < with &lt;, > with &gt;, " with &quot;, ' with &apos;.
    // 3. Copies all other characters unchanged.
    //
    // Parameters:
    // - value: The string to escape.
    //
    // Returns:
    // - The escaped string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // Escapes the five XML special characters (& first) so user input
    // can be embedded into a params document without breaking it.
    static std::string escape(const std::string& value);
};

}
