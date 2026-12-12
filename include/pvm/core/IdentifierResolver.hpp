#pragma once

#include <pvm/core/Identifiable.hpp>

#include <string>
#include <vector>

namespace pvm {

// Resolves user input ("5", a full/short UUID, a name) to an index into
// a list of records. Shared by the VM and VDI commands so both accept
// exactly the same identifiers.
//
// Matching order:
//   1. row number
//   2. full UUID, then a UUID prefix of at least 8 characters
//   3. exact name, then case-insensitive name
// An all-digit id that is out of range as a row number but could still
// be an all-digit uuid prefix (8+ hex digits) falls through to the
// uuid/name paths; ids too long to ever be a row number skip it
// entirely, so stol() never sees absurd input.
// Ambiguous matches throw with the list of candidates instead of
// guessing; error messages name the family via 'noun' and hint the
// listing command via 'listCommand'.
class IdentifierResolver {
public:
    // Brief:
    // Resolves a user-supplied identifier to a zero-based index into the items list.
    //
    // Algorithm:
    // 1. Throws if the items list is empty.
    // 2. Throws if the identifier string is empty.
    // 3. If the id is all digits and not too long, treats it as a row number:
    //    - If the number is in range [1, items.size()], returns number - 1.
    //    - If out of range and the id does not look like a UUID, throws a row-number error.
    //    - If out of range but the id could be a UUID prefix, continues to step 4.
    // 4. Tries UUID matching: full UUID (case-insensitive) or prefix of at least 8 hex chars.
    //    - Returns the index on a single match.
    //    - Throws an ambiguous error on multiple matches.
    // 5. Tries exact name matching (case-sensitive).
    //    - Returns the index on a single match.
    //    - Throws an ambiguous error on multiple matches.
    // 6. Tries case-insensitive name matching.
    //    - Returns the index on a single match.
    //    - Throws an ambiguous error on multiple matches.
    // 7. Throws an identifier-not-found error if nothing matched.
    //
    // Parameters:
    // - items: The list of records to search.
    // - id: The user-supplied identifier (row number, UUID, or name).
    // - noun: The object type name for error messages ("VM" or "Desktop").
    // - listCommand: The command to list items, used in error hints.
    // - emptyListMessage: The error message when the list is empty.
    //
    // Returns:
    // - A zero-based index into 'items'.
    //
    // Errors:
    // - Throws std::runtime_error when the list is empty, the identifier is empty,
    //   no match is found, the row number is out of range, or the identifier is ambiguous.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - IdentifierResolver::isRowNumber(), IdentifierResolver::looksLikeUuid(),
    //   IdentifierResolver::matchUuid(), Error::rowNumberNotFound(),
    //   Error::missingIdentifier(), Error::identifierNotFound(),
    //   Error::ambiguousIdentifier().
    static int resolve(
        const std::vector<Identifiable>& items,
        const std::string& id,
        const std::string& noun,            // "VM" / "Desktop"
        const std::string& listCommand,     // "vms" / "vdis"
        const std::string& emptyListMessage // e.g. "No virtual machines found."
    );

    // Brief:
    // Checks whether an identifier is a pure row number (all digits).
    //
    // Algorithm:
    // 1. Returns false if the string is empty.
    // 2. Returns true if every character is a digit.
    //
    // Parameters:
    // - id: The identifier string to check.
    //
    // Returns:
    // - true when the id consists only of digits, false otherwise.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // True for purely digit ids (row numbers).
    static bool isRowNumber(const std::string& id);

    // Brief:
    // Checks whether an identifier could be a UUID or UUID prefix rather than a row number or name.
    //
    // Algorithm:
    // 1. Returns false if the id is shorter than 8 characters.
    // 2. Returns false if any character is not a hex digit (0-9, a-f, A-F) or hyphen.
    // 3. Returns true otherwise.
    //
    // Parameters:
    // - id: The identifier string to check.
    //
    // Returns:
    // - true when the id looks like a UUID or UUID prefix.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // True for ids that could be a UUID or UUID prefix rather than a
    // row number or a name: at least 8 characters of hex digits and
    // hyphens only. The power actions use it to decide whether the
    // cross-family (global) uuid search is needed.
    static bool looksLikeUuid(const std::string& id);

    // Brief:
    // Matches a UUID or UUID prefix against a list of items (case-insensitive).
    //
    // Algorithm:
    // 1. Lowercases the id for comparison.
    // 2. Scans all items for an exact UUID match (case-insensitive).
    // 3. If no exact match and the id is at least 8 characters, scans for items whose UUID starts with the id.
    // 4. Returns the index on exactly one match.
    // 5. Throws an ambiguous error on multiple matches.
    // 6. Returns -1 when nothing matches.
    //
    // Parameters:
    // - items: The list of records to search.
    // - id: The UUID or UUID prefix to match.
    // - noun: The object type name for error messages.
    //
    // Returns:
    // - The matching index, or -1 when nothing matches.
    //
    // Errors:
    // - Throws std::runtime_error when multiple items match the UUID/prefix.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - Format::toLower(), Error::ambiguousIdentifier().
    // The uuid stage of resolve(): full UUID (case-insensitive) or a
    // prefix of at least 8 characters, matched against 'items'.
    // Returns an index or -1 when nothing matches; throws on ambiguous
    // matches. Exposed so the global uuid search can reuse it per family.
    static int matchUuid(
        const std::vector<Identifiable>& items,
        const std::string& id,
        const std::string& noun
    );
};

}
