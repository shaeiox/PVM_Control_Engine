#include <pvm/shell/CommandHistory.hpp>
#include <pvm/shell/InputParser.hpp>
#include <pvm/core/Error.hpp>
#include <ostream>
#include <algorithm>

namespace pvm {
namespace {
bool authenticationInput(const std::string& line) {
    // Partial parsing also excludes login with an unfinished quoted argument.
    // Skip only known command prefixes; don't try to guess secrets in arbitrary
    // object names or misspelled commands. Prompts never call record().
    const auto words = InputParser::parse(line, true).words;
    std::size_t i = 0;
    while (i < words.size()) {
        if (words[i] == "do" || words[i] == "--debug" || words[i] == "--no-log")
            ++i;
        else if (words[i] == "--query-concurrency") {
            if (words.size() - i < 2) return false;
            i += 2;
        } else
            return words[i] == "login" || words[i] == "logout";
    }
    return false;
}
} // namespace
bool CommandHistory::record(const std::string& line) {
    if (line.size() > InputParser::maxLineBytes || line.find_first_not_of(' ') == std::string::npos ||
        !InputParser::safeText(line) || authenticationInput(line))
        return false;
    // At this small fixed bound a vector is simpler than a ring buffer. Insert
    // first so a failed allocation does not discard an existing entry.
    entries_.push_back(line);
    if (entries_.size() > maxEntries) entries_.erase(entries_.begin());
    resetNavigation();
    return true;
}
void CommandHistory::clear() {
    entries_.clear();
    resetNavigation();
}
void CommandHistory::print(std::ostream& output) const {
    if (entries_.empty()) {
        Error::show(Error::historyEmpty(), output);
        return;
    }
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const auto& line = entries_[i];
        const bool unicode = std::any_of(line.begin(), line.end(),
                                        [](unsigned char c) { return c >= 0x80; });
        // Digits/spaces are directionally neutral: a Persian first word can
        // otherwise make the whole row RTL in bidi-aware terminals. LRM fixes
        // the paragraph direction; LRI/PDI isolate the command from its number.
        // These are display-only, zero-width marks, NEVER stored or recalled.
        // A Persian run keeps its natural letter order; do not use LRO/reversal.
        // Spell intentional controls as UTF-8 bytes: separate Unicode escapes
        // can trigger GCC's unpaired-bidi warning within each string literal.
        if (unicode) output << "\xE2\x80\x8E"; // U+200E LRM
        output << i + 1 << "  ";
        if (unicode) output << "\xE2\x81\xA6"; // U+2066 LRI
        output << line;
        if (unicode) output << "\xE2\x81\xA9"; // U+2069 PDI
        output << '\n';
    }
}
void CommandHistory::resetNavigation() {
    position_ = entries_.size();
    draft_.clear();
}
const std::string* CommandHistory::previous(const std::string& currentDraft) {
    if (position_ == 0) return nullptr;
    if (position_ == entries_.size()) draft_ = currentDraft;
    return &entries_[--position_];
}
const std::string* CommandHistory::next() {
    if (position_ == entries_.size()) return nullptr;
    ++position_;
    return position_ == entries_.size() ? &draft_ : &entries_[position_];
}
} // namespace pvm
