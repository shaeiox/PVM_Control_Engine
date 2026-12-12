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
    // Maximum number of history entries retained.
    static constexpr std::size_t maxEntries = 200;

    // Brief:
    // Records a submitted command line in history.
    //
    // Algorithm:
    // 1. Returns false if the line exceeds maxLineBytes, is blank-only, has unsafe text,
    //    or is authentication input (login/logout).
    // 2. Appends the line to the entries vector (insert first so a failed allocation
    //    does not discard an existing entry).
    // 3. If the size exceeds maxEntries, removes the oldest entry.
    // 4. Resets navigation state.
    // 5. Returns true.
    //
    // Parameters:
    // - line: The submitted command line to record.
    //
    // Returns:
    // - true when the line was recorded, false when it was rejected.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Modifies the internal entries vector.
    // - Resets navigation position.
    //
    // Dependencies:
    // - InputParser::maxLineBytes, InputParser::safeText(), authenticationInput().
    bool record(const std::string& line);

    // Brief:
    // Clears all history entries and resets navigation.
    //
    // Algorithm:
    // 1. Clears the entries vector.
    // 2. Resets navigation state.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Clears all history entries.
    // - Resets navigation position.
    //
    // Dependencies:
    // - None.
    void clear();

    // Brief:
    // Prints all history entries to the given output stream.
    //
    // Algorithm:
    // 1. If empty, shows "History is empty." and returns.
    // 2. Iterates over entries and prints each with its 1-based number.
    //
    // Parameters:
    // - output: The output stream to write to.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Writes to the output stream.
    //
    // Dependencies:
    // - Error::historyEmpty().
    void print(std::ostream& output) const;

    // Brief:
    // Returns a const reference to the history entries.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the vector of history entry strings.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    const std::vector<std::string>& entries() const { return entries_; }

    // Brief:
    // Resets navigation to the end of the history list (ready for Up/Down).
    //
    // Algorithm:
    // 1. Sets position to entries_.size().
    // 2. Clears the draft.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Resets navigation position and draft.
    //
    // Dependencies:
    // - None.
    // Begin a new edit. Navigation never records or modifies submitted entries.
    void resetNavigation();
    // Brief:
    // Returns the previous history entry for Up navigation.
    //
    // Algorithm:
    // 1. Returns nullptr if position is 0 (already at the oldest entry).
    // 2. If position is at the end, saves the current draft.
    // 3. Decrements position and returns a pointer to the entry.
    //
    // Parameters:
    // - currentDraft: The current draft text to save when starting navigation.
    //
    // Returns:
    // - A pointer to the previous entry, or nullptr at the boundary.
    //   Pointers remain valid until mutation.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - May save the current draft.
    // - Decrements the navigation position.
    //
    // Dependencies:
    // - None.
    // nullptr means no movement. Returned pointers remain valid until mutation.
    const std::string* previous(const std::string& currentDraft);
    // Brief:
    // Returns the next history entry for Down navigation.
    //
    // Algorithm:
    // 1. Returns nullptr if position is at the end.
    // 2. Increments position.
    // 3. If position is now at the end, returns a pointer to the draft.
    // 4. Otherwise returns a pointer to the entry at the new position.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A pointer to the next entry or draft, or nullptr at the boundary.
    //   Pointers remain valid until mutation.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Increments the navigation position.
    //
    // Dependencies:
    // - None.
    const std::string* next();

  private:
    std::vector<std::string> entries_;
    std::size_t position_ = 0;
    std::string draft_;
};
} // namespace pvm
