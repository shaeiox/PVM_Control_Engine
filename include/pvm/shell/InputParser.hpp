#pragma once
#include <string>
#include <vector>
namespace pvm {
// Brief:
// Holds the result of parsing a command line into words.
struct ParsedInput {
    std::vector<std::string> words;       // The parsed words/tokens.
    std::vector<bool> quoted;             // Whether each word was quoted.
    std::vector<std::size_t> starts;      // Start position of each word in the original line.
    bool trailingSpace = false;           // Whether the line ended with a space outside quotes.
    std::string error;                    // Non-empty when parsing failed.
};

// Brief:
// Parses and validates command-line input.
class InputParser {
  public:
    // Maximum line length in bytes (4096).
    static constexpr std::size_t maxLineBytes = 4096;

    // Brief:
    // Parses a command line into words, handling quotes, escapes, and spaces.
    //
    // Algorithm:
    // 1. Returns an error if the line exceeds maxLineBytes.
    // 2. Iterates over each character:
    //    - Rejects control characters (below 32 or DEL).
    //    - Skips spaces outside words.
    //    - Handles backslash escapes (except inside single quotes).
    //    - Handles single and double quotes.
    //    - Rejects shell operators (; | & < > ` `).
    //    - Accumulates characters into the current word.
    // 3. At the end, if not partial and a quote or escape is unclosed, returns an error.
    // 4. Appends the final word if one is active.
    // 5. Sets trailingSpace if the line ends with a space outside quotes.
    // 6. Returns an error if more than 64 words.
    // 7. Validates each word is safe UTF-8 text.
    //
    // Parameters:
    // - line: The input line to parse.
    // - partial: When true, allows unclosed quotes/escapes (used for tab completion).
    //
    // Returns:
    // - A ParsedInput with words, quoted flags, start positions, trailingSpace, and any error.
    //
    // Errors:
    // - Never throws; errors are reported via ParsedInput::error.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - InputParser::safeText(), Error::inputTooLong(), Error::controlCharactersUnsupported(),
    //   Error::shellOperatorsUnsupported(), Error::unclosedInput(),
    //   Error::argumentLimitExceeded(), Error::invalidInputEncoding().
    static ParsedInput parse(const std::string& line, bool partial = false);
    // Brief:
    // Quotes a token for safe display or re-entry, wrapping in double quotes if it contains special characters.
    //
    // Algorithm:
    // 1. If the token is empty or contains no special characters, returns it unchanged.
    // 2. Otherwise wraps it in double quotes, escaping backslashes and double quotes inside.
    //
    // Parameters:
    // - token: The token to quote.
    //
    // Returns:
    // - The quoted token string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static std::string quote(const std::string& token);
    // Brief:
    // Checks whether a string contains only safe UTF-8 text (no control characters, valid encoding).
    //
    // Algorithm:
    // 1. Iterates over each byte.
    // 2. Rejects bytes below 32 or equal to 127 (control characters).
    // 3. For bytes >= 128, validates UTF-8 sequence structure (leading byte, continuation bytes,
    //    overlong sequences, surrogates, values > 0x10ffff, and C0-C1 / F5-F7 ranges).
    // 4. Returns true when all bytes are valid.
    //
    // Parameters:
    // - text: The string to validate.
    //
    // Returns:
    // - true when the text is safe UTF-8 without control characters.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static bool safeText(const std::string& text);
};
} // namespace pvm
