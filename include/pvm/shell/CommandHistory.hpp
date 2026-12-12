#pragma once
#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

namespace pvm {
// Session-local source of truth for both `history` and Up/Down. No terminal,
// backend, persistence, or execution dependency. Submitted entries are immutable.
class CommandHistory {
  public:
    static constexpr std::size_t maxEntries = 200;

    // Call once for an Enter-submitted, non-overflowed line, before validation.
    // Keeps errors and duplicates; excludes blank/unsafe/oversized/auth input.
    bool record(const std::string& line);
    void clear();
    void print(std::ostream& output) const;
    const std::vector<std::string>& entries() const { return entries_; }

    // Begin a new edit. Navigation never records or modifies submitted entries.
    void resetNavigation();
    // nullptr means no movement. Returned pointers remain valid until mutation.
    const std::string* previous(const std::string& currentDraft);
    const std::string* next();

  private:
    std::vector<std::string> entries_;
    std::size_t position_ = 0;
    std::string draft_;
};
} // namespace pvm
