#pragma once
#include <string>
#include <vector>
namespace pvm {
struct ParsedInput {
    std::vector<std::string> words;
    std::vector<bool> quoted;
    std::vector<std::size_t> starts;
    bool trailingSpace = false;
    std::string error;
};
class InputParser {
  public:
    static constexpr std::size_t maxLineBytes = 4096;
    static ParsedInput parse(const std::string& line, bool partial = false);
    static std::string quote(const std::string& token);
    static bool safeText(const std::string& text);
};
} // namespace pvm
