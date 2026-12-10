#include <pvm/core/IdentifierResolver.hpp>

#include <pvm/core/Format.hpp>

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

namespace {

// Ids longer than this can never be a row number; the length guard also
// keeps absurd all-digit input away from stol(), which would otherwise
// throw an unreadable out_of_range("stol").
constexpr size_t kMaxRowNumberDigits = 18;

bool allDigits(const string& value) {
    if (value.empty()) {
        return false;
    }

    for (char c : value) {
        if (!isdigit((unsigned char) c)) {
            return false;
        }
    }

    return true;
}

// Builds the "N candidates" error when an identifier matches several items.
string ambiguousError(
    const string& id,
    const vector<Identifiable>& items,
    const vector<int>& matches,
    const string& noun
) {
    string message =
        "Ambiguous identifier '" + id + "' matches "
        + to_string(matches.size()) + " " + noun + "s:";

    for (int index : matches) {
        message += "\n  #" + to_string(items[index].number)
            + "  " + items[index].name
            + "  (" + items[index].uuid + ")";
    }

    message += "\nUse the row number or the full UUID.";

    return message;
}

}

bool IdentifierResolver::isRowNumber(const string& id) {
    return allDigits(id);
}

bool IdentifierResolver::looksLikeUuid(const string& id) {
    if (id.size() < 8) {
        return false;
    }

    for (char c : id) {
        const bool hex = isdigit((unsigned char) c)
            || (c >= 'a' && c <= 'f')
            || (c >= 'A' && c <= 'F');

        if (!hex && c != '-') {
            return false;
        }
    }

    return true;
}

int IdentifierResolver::matchUuid(
    const vector<Identifiable>& items,
    const string& id,
    const string& noun
) {
    vector<int> matches;

    // Full UUID (case-insensitive).
    const string needle = Format::toLower(id);

    for (size_t i = 0; i < items.size(); ++i) {
        if (Format::toLower(items[i].uuid) == needle) {
            matches.push_back((int) i);
        }
    }

    // UUID prefix — at least 8 characters, to stay unambiguous in
    // practice (128-bit UUIDs share 8-char prefixes very rarely).
    if (matches.empty() && id.size() >= 8) {
        for (size_t i = 0; i < items.size(); ++i) {
            if (
                Format::toLower(items[i].uuid)
                    .rfind(needle, 0) == 0
            ) {
                matches.push_back((int) i);
            }
        }
    }

    if (matches.size() == 1) {
        return matches[0];
    }

    if (matches.size() > 1) {
        throw runtime_error(ambiguousError(id, items, matches, noun));
    }

    return -1;
}

int IdentifierResolver::resolve(
    const vector<Identifiable>& items,
    const string& id,
    const string& noun,
    const string& listCommand,
    const string& emptyListMessage
) {
    if (items.empty()) {
        throw runtime_error(emptyListMessage);
    }

    if (id.empty()) {
        throw runtime_error("Missing identifier.");
    }

    // 1) Row number from the list view.
    if (allDigits(id) && id.size() <= kMaxRowNumberDigits) {
        long number = stol(id);

        if (number >= 1 && number <= (long) items.size()) {
            return (int) (number - 1);
        }

        // Out of range. Keep the number error — unless the id could
        // still be a uuid prefix that happens to be all digits (hex
        // 0-9), in which case the uuid/name paths below get a chance.
        if (!looksLikeUuid(id)) {
            throw runtime_error(
                "No " + noun + " with number " + id
                + " (available: 1.." + to_string(items.size()) + ")."
                + " Run 'sbell-client " + listCommand + "' to list them."
            );
        }
    }

    // 2) Full UUID or UUID prefix (shared with the global uuid search).
    int uuidMatch = matchUuid(items, id, noun);

    if (uuidMatch >= 0) {
        return uuidMatch;
    }

    // 3a) Exact name.
    const string needle = Format::toLower(id);

    vector<int> matches;

    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].name == id) {
            matches.push_back((int) i);
        }
    }

    if (matches.size() == 1) {
        return matches[0];
    }

    if (matches.size() > 1) {
        throw runtime_error(ambiguousError(id, items, matches, noun));
    }

    // 3b) Case-insensitive name.
    for (size_t i = 0; i < items.size(); ++i) {
        if (Format::toLower(items[i].name) == needle) {
            matches.push_back((int) i);
        }
    }

    if (matches.size() == 1) {
        return matches[0];
    }

    if (matches.size() > 1) {
        throw runtime_error(ambiguousError(id, items, matches, noun));
    }

    throw runtime_error(
        "No " + noun + " matches '" + id + "'."
        + " Run 'sbell-client " + listCommand + "' to list them."
    );
}

}
