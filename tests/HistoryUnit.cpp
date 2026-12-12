#include <pvm/shell/CommandHistory.hpp>
#include <pvm/shell/InputParser.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace pvm;
namespace {
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
void expect(const std::string* value, const std::string& text) {
    check(value && *value == text, "history navigation value");
}
}
int main() {
    try {
        CommandHistory history;
        check(!history.previous("") && !history.next(), "empty navigation");
        std::ostringstream empty;
        history.print(empty);
        check(empty.str() == "History is empty.\n", "empty presentation");
        for (const auto& line : std::vector<std::string>{
                 "verison", "vm info \"unclosed", "vms; quit", "--query-concurrency bad vms",
                 "help", "version", "version", "  info 'سرور اصلی'  "})
            check(history.record(line), "safe submitted input including errors/duplicates");
        const auto original = history.entries();
        check(original.size() == 8 && original[5] == original[6], "duplicates retained");
        for (const auto& line : std::vector<std::string>{
                 "", "   ", "login operator", "logout", "--debug login operator",
                 "do --no-log login \"unfinished", "--query-concurrency invalid do logout",
                 "'login' operator", "do --debug logout", "vm\ninfo", "vm\tinfo",
                 std::string("vm\0info", 7), std::string("\xc0\xaf", 2), "bad\033[2J",
                 std::string(InputParser::maxLineBytes + 1, 'x')})
            check(!history.record(line), "blank/secret/unsafe/oversized exclusion");
        check(history.entries() == original, "rejections do not change history");
        history.resetNavigation();
        for (auto i = original.rbegin(); i != original.rend(); ++i)
            expect(history.previous("draft"), *i);
        check(!history.previous("ignored edit"), "oldest boundary");
        for (std::size_t i = 1; i < original.size(); ++i) expect(history.next(), original[i]);
        expect(history.next(), "draft");
        check(!history.next(), "draft boundary");
        history.resetNavigation();
        expect(history.previous("new draft"), original.back());
        expect(history.previous("edited recalled line"), original[original.size() - 2]);
        expect(history.next(), original.back());
        expect(history.next(), "new draft");
        check(history.entries() == original, "recall edits never overwrite submitted entries");
        // Draft bytes must be restored exactly, not C-string-truncated into a
        // potentially executable prefix. They are not stored as history entries.
        history.resetNavigation();
        const std::string unsafeDraft("vms\0junk", 8);
        history.previous(unsafeDraft);
        expect(history.next(), unsafeDraft);
        history.clear();
        check(history.entries().empty() && !history.next() && !history.previous(""), "clear resets all state");
        const auto longest = std::string(InputParser::maxLineBytes, 'x');
        check(history.record(longest), "full buffer limit accepted without truncation");
        expect(history.previous(""), longest);
        history.clear();
        for (std::size_t i = 0; i < CommandHistory::maxEntries + 5; ++i)
            history.record("entry-" + std::to_string(i));
        check(history.entries().size() == CommandHistory::maxEntries, "entry bound");
        check(history.entries().front() == "entry-5", "oldest eviction");
        std::ostringstream out;
        history.print(out);
        check(out.str().find("1  entry-5\n") == 0, "oldest first display");
        check(out.str().find("200  entry-204\n") != std::string::npos, "newest last display");
        check(CommandCatalog::validate({"history"}, true).empty(), "history command");
        check(CommandCatalog::validate({"history", "clear"}, true).empty(), "clear command");
        check(!CommandCatalog::validate({"history", "unknown"}, true).empty(), "invalid subcommand");
        check(!CommandCatalog::validate({"history"}, false).empty(), "session-only command");
        std::cout << "History policy, display, bounds and navigation passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
