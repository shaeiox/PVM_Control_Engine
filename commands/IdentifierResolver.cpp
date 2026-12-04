#include "IdentifierResolver.hpp"

#include "../utils/Format.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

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
    if (allDigits(id)) {
        long number = stol(id);

        if (number < 1 || number > (long) items.size()) {
            throw runtime_error(
                "No " + noun + " with number " + id
                + " (available: 1.." + to_string(items.size()) + ")."
                + " Run 'sbell-client " + listCommand + "' to list them."
            );
        }

        return (int) (number - 1);
    }

    const string needle = Format::toLower(id);

    vector<int> matches;

    // 2a) Full UUID (case-insensitive).
    for (size_t i = 0; i < items.size(); ++i) {
        if (Format::toLower(items[i].uuid) == needle) {
            matches.push_back((int) i);
        }
    }

    // 2b) UUID prefix — at least 8 characters, to stay unambiguous in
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

    // 3a) Exact name.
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