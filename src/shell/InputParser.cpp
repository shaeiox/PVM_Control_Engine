#include <pvm/shell/InputParser.hpp>
#include <cstdint>
namespace pvm {
bool InputParser::safeText(const std::string& text) {
    for (std::size_t i = 0; i < text.size();) {
        unsigned char c = text[i++];
        if (c < 32 || c == 127)
            return false;
        if (c < 128)
            continue;
        unsigned extra;
        std::uint32_t cp;
        if (c >= 0xc2 && c <= 0xdf) {
            extra = 1;
            cp = c & 31;
        } else if (c >= 0xe0 && c <= 0xef) {
            extra = 2;
            cp = c & 15;
        } else if (c >= 0xf0 && c <= 0xf4) {
            extra = 3;
            cp = c & 7;
        } else
            return false;
        unsigned width = extra;
        if (text.size() - i < extra)
            return false;
        while (extra--) {
            unsigned char next = text[i++];
            if ((next & 0xc0) != 0x80)
                return false;
            cp = (cp << 6) | (next & 63);
        }
        if ((width == 2 && cp < 0x800) || (width == 3 && cp < 0x10000) || cp > 0x10ffff ||
            (cp >= 0xd800 && cp <= 0xdfff) || (cp >= 0x80 && cp <= 0x9f))
            return false;
    }
    return true;
}
ParsedInput InputParser::parse(const std::string& line, bool partial) {
    ParsedInput result;
    if (line.size() > maxLineBytes) {
        result.error = "Input exceeds 4096 bytes; nothing executed.";
        return result;
    }
    std::string word;
    char quote = 0;
    bool escaped = false, active = false, quoted = false;
    std::size_t start = 0;
    auto append = [&]() {
        result.words.push_back(word);
        result.quoted.push_back(quoted);
        result.starts.push_back(start);
        word.clear();
        active = quoted = false;
    };
    for (std::size_t i = 0; i < line.size(); ++i) {
        unsigned char c = line[i];
        if (c < 32 || c == 127) {
            result.error = "Control characters and multiline input are not supported.";
            return result;
        }
        if (!active && c == ' ')
            continue;
        if (!active) {
            active = true;
            start = i;
        }
        if (escaped) {
            word += char(c);
            escaped = false;
            continue;
        }
        if (c == '\\' && quote != '\'') {
            escaped = true;
            quoted = true;
            continue;
        }
        if (quote) {
            if (c == quote)
                quote = 0;
            else
                word += char(c);
            continue;
        }
        if (c == '\'' || c == '"') {
            quote = char(c);
            quoted = true;
            continue;
        }
        if (c == ' ') {
            append();
            continue;
        }
        if (c == ';' || c == '|' || c == '&' || c == '<' || c == '>' || c == '`') {
            result.error = "Shell operators are not supported. Quote literal names containing "
                           "special characters.";
            return result;
        }
        word += char(c);
    }
    if (!partial && (quote || escaped)) {
        result.error = "Unclosed quote or trailing escape; nothing executed.";
        return result;
    }
    if (active)
        append();
    result.trailingSpace = !line.empty() && line.back() == ' ' && !quote && !escaped;
    if (result.words.size() > 64)
        result.error = "Too many arguments (maximum 64).";
    for (const auto& token : result.words)
        if (!safeText(token))
            result.error = "Invalid UTF-8 or control characters in input.";
    return result;
}
std::string InputParser::quote(const std::string& token) {
    if (!token.empty() && token.find_first_of(" \"'\\;|&<>`?$()") == std::string::npos)
        return token;
    std::string result = "\"";
    for (char c : token) {
        if (c == '\\' || c == '"')
            result += '\\';
        result += c;
    }
    return result + '"';
}
} // namespace pvm
