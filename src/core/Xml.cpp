#include <pvm/core/Xml.hpp>

using namespace std;

namespace pvm {

string Xml::sub(const string& xml, const string& tag, size_t from) {
    const string open = "<" + tag + ">";
    const string close = "</" + tag + ">";

    size_t openPos = xml.find(open, from);

    if (openPos == string::npos) {
        return "";
    }

    size_t valueStart = openPos + open.size();

    size_t closePos = xml.find(close, valueStart);

    if (closePos == string::npos) {
        return "";
    }

    return xml.substr(valueStart, closePos - valueStart);
}

string Xml::text(const string& xml, const string& tag, size_t from) {
    return trim(stripCdata(sub(xml, tag, from)));
}

size_t Xml::after(const string& xml, const string& tag, size_t from) {
    const string open = "<" + tag + ">";
    const string close = "</" + tag + ">";

    size_t openPos = xml.find(open, from);

    if (openPos == string::npos) {
        return string::npos;
    }

    size_t closePos = xml.find(close, openPos + open.size());

    if (closePos == string::npos) {
        return string::npos;
    }

    return closePos + close.size();
}

vector<string> Xml::blocks(
    const string& xml,
    const string& openTag,
    const string& closeTag
) {
    vector<string> result;

    size_t pos = 0;

    while (true) {
        size_t openPos = xml.find(openTag, pos);

        if (openPos == string::npos) {
            break;
        }

        size_t valueStart = openPos + openTag.size();

        size_t closePos = xml.find(closeTag, valueStart);

        if (closePos == string::npos) {
            break;
        }

        result.push_back(
            xml.substr(valueStart, closePos - valueStart)
        );

        pos = closePos + closeTag.size();
    }

    return result;
}

string Xml::stripCdata(const string& value) {
    const string open = "<![CDATA[";
    const string close = "]]>";

    string trimmed = trim(value);

    if (
        trimmed.size() >= open.size() + close.size()
        && trimmed.compare(0, open.size(), open) == 0
        && trimmed.compare(
            trimmed.size() - close.size(),
            close.size(),
            close
        ) == 0
    ) {
        return trimmed.substr(
            open.size(),
            trimmed.size() - open.size() - close.size()
        );
    }

    return trimmed;
}

string Xml::trim(const string& value) {
    size_t start = 0;
    size_t end = value.size();

    while (
        start < end
        && (
            value[start] == ' '
            || value[start] == '\t'
            || value[start] == '\n'
            || value[start] == '\r'
        )
    ) {
        ++start;
    }

    while (
        end > start
        && (
            value[end - 1] == ' '
            || value[end - 1] == '\t'
            || value[end - 1] == '\n'
            || value[end - 1] == '\r'
        )
    ) {
        --end;
    }

    return value.substr(start, end - start);
}

string Xml::escape(const string& value) {
    string out;
    out.reserve(value.size());

    for (char c : value) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out += c;        break;
        }
    }

    return out;
}

}
