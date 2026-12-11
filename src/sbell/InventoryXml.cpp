#include <functional>
#include <pvm/core/Error.hpp>
#include <pvm/core/IdentifierResolver.hpp>
#include <pvm/core/Xml.hpp>
#include <pvm/sbell/InventoryXml.hpp>
#include <string_view>
#include <vector>

namespace pvm {
namespace {
struct Element {
    std::string_view name;
    std::size_t content, end, depth;
};
[[noreturn]] void malformed() { throw InventoryParseError(Error::invalidInventoryXml()); }
bool space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
std::string_view trim(std::string_view s) {
    while (!s.empty() && space(s.front()))
        s.remove_prefix(1);
    while (!s.empty() && space(s.back()))
        s.remove_suffix(1);
    return s;
}
bool nameCharacter(char c, bool first) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
           (!first && ((c >= '0' && c <= '9') || c == '-' || c == '.'));
}
// Bounded nesting, no DTD/entity expansion, and no DOM allocation. Comments and
// CDATA are skipped as units so tag-looking text cannot create fake records.
void scan(std::string_view xml, bool document, const std::function<void(Element)> &visit) {
    struct Open {
        std::string_view name;
        std::size_t content;
    };
    std::vector<Open> stack;
    std::size_t pos = 0, roots = 0;
    bool declaration = false;
    for (unsigned char c : xml)
        if (c < 32 && c != '\t' && c != '\n' && c != '\r')
            malformed();
    while (pos < xml.size()) {
        if (xml[pos] != '<') {
            auto end = xml.find('<', pos);
            if (end == std::string_view::npos)
                end = xml.size();
            // Process currently merges stdout/stderr. Plain text after the
            // closed response is tolerated; a second root/tag is not.
            if (stack.empty() && !trim(xml.substr(pos, end - pos)).empty() &&
                !(document && roots == 1))
                malformed();
            pos = end;
            continue;
        }
        if (xml.substr(pos, 4) == "<!--") {
            auto end = xml.find("-->", pos + 4);
            if (end == std::string_view::npos ||
                xml.substr(pos + 4, end - pos - 4).find("--") != std::string_view::npos)
                malformed();
            pos = end + 3;
            continue;
        }
        if (xml.substr(pos, 9) == "<![CDATA[") {
            auto end = xml.find("]]>", pos + 9);
            if (stack.empty() || end == std::string_view::npos)
                malformed();
            pos = end + 3;
            continue;
        }
        if (xml.substr(pos, 5) == "<?xml" && pos + 5 < xml.size() && space(xml[pos + 5])) {
            auto end = xml.find("?>", pos + 5);
            if (!document || declaration || roots || !stack.empty() ||
                end == std::string_view::npos)
                malformed();
            declaration = true;
            pos = end + 2;
            continue;
        }
        auto end = xml.find('>', pos + 1);
        if (end == std::string_view::npos)
            malformed();
        auto tag = trim(xml.substr(pos + 1, end - pos - 1));
        bool closing = !tag.empty() && tag.front() == '/';
        bool empty = !tag.empty() && tag.back() == '/';
        if (closing)
            tag.remove_prefix(1);
        if (empty)
            tag.remove_suffix(1);
        tag = trim(tag);
        if (tag.empty() || (closing && empty))
            malformed();
        for (std::size_t i = 0; i < tag.size(); ++i)
            if (!nameCharacter(tag[i], i == 0))
                malformed();
        if (closing) {
            if (stack.empty() || stack.back().name != tag)
                malformed();
            auto open = stack.back();
            stack.pop_back();
            visit({tag, open.content, pos, stack.size()});
        } else {
            if (stack.empty() && ++roots > 1 && document)
                malformed();
            if (stack.size() >= 128)
                malformed();
            if (empty)
                visit({tag, end, end, stack.size()});
            else
                stack.push_back({tag, end + 1});
        }
        pos = end + 1;
    }
    if (!stack.empty() || (document && roots != 1))
        malformed();
}
std::string scalar(const std::string &xml, const Element &e) {
    auto raw = Xml::trim(xml.substr(e.content, e.end - e.content));
    if (raw.compare(0, 9, "<![CDATA[") == 0 && raw.size() >= 12 &&
        raw.compare(raw.size() - 3, 3, "]]>") == 0) {
        if (raw.find("]]>", 9) != raw.size() - 3)
            malformed();
        return Xml::trim(Xml::stripCdata(raw));
    }
    if (raw.find('<') != std::string::npos)
        malformed();
    return raw;
}
} // namespace
InventoryXml::Response InventoryXml::read(const std::string &xml, const std::string &objectTag) {
    Response response;
    std::size_t statuses = 0;
    Element lastObject{};
    bool haveObject = false;
    // Some sbell failures are bare sibling tags, without a response wrapper.
    const bool fragment = trim(xml).substr(0, 8) == "<status>";
    scan(xml, !fragment, [&](Element e) {
        if (e.depth == (fragment ? 0u : 1u) && e.name == "status") {
            if (++statuses != 1)
                malformed();
            const auto status = scalar(xml, e);
            if (status != "success" && status != "error")
                malformed();
            response.success = status == "success";
        }
        if (e.name == objectTag) {
            if (e.depth == 0 && !fragment)
                malformed();
            auto object = xml.substr(e.content, e.end - e.content);
            // Inventory records cannot be nested inside another record.
            if (haveObject && lastObject.content >= e.content && lastObject.end <= e.end)
                malformed();
            lastObject = e;
            haveObject = true;
            response.objects.push_back(std::move(object));
        } else if (e.name.substr(0, 4) == "pvm_" && e.name.size() >= 4 &&
                   e.name.substr(e.name.size() - 4) == "_obj") {
            throw InventoryParseError(Error::unexpectedInventoryObject());
        }
    });
    if (statuses != 1)
        malformed();
    return response;
}
InventoryXml::Identity InventoryXml::identity(const std::string &object) {
    Identity result;
    bool uuid = false, name = false;
    scan(object, false, [&](Element e) {
        if (e.depth != 0)
            return;
        if (e.name == "uuid") {
            if (uuid)
                malformed();
            uuid = true;
            result.uuid = scalar(object, e);
        } else if (e.name == "name") {
            if (name)
                malformed();
            name = true;
            result.name = scalar(object, e);
        }
    });
    if (!uuid || !name || result.name.empty() || result.uuid.size() > 128 || result.uuid.empty() ||
        result.uuid.front() == '-' || !IdentifierResolver::looksLikeUuid(result.uuid))
        throw InventoryParseError(Error::invalidInventoryIdentity());
    return result;
}
} // namespace pvm
