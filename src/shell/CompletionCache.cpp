#include <pvm/shell/CompletionCache.hpp>
#include <pvm/shell/InputParser.hpp>
#include <pvm/core/IdentifierResolver.hpp>
#include <pvm/core/Format.hpp>
#include <algorithm>
#include <map>
#include <sstream>
#include <unordered_set>
namespace pvm {
namespace {
template <class Record> CompletionSnapshot snapshot(const std::vector<Record>& records) {
    CompletionSnapshot result;
    result.loaded = true;
    result.updated = std::chrono::steady_clock::now();
    for (const auto& record : records) {
        if (record.name.empty() || record.uuid.empty() || !InputParser::safeText(record.name) ||
            !InputParser::safeText(record.uuid) || record.name.size() > 1024 ||
            record.uuid.size() > 128 || !IdentifierResolver::looksLikeUuid(record.uuid) ||
            record.uuid[0] == '-') {
            result.limited = true;
            continue;
        }
        std::size_t cost = sizeof(CompletionItem) + record.name.size() + record.uuid.size() + 2;
        if (result.items.size() >= CompletionCache::maxEntries ||
            cost > CompletionCache::maxBytes - result.bytes) {
            result.limited = true;
            break;
        }
        result.items.push_back({record.name, record.uuid});
        result.bytes += cost;
    }
    // Duplicate names resolve to UUID suggestions, including duplicates outside
    // the retained prefix of an oversized inventory. Keep the original name
    // for prefix matching but mark its insertion token as UUID-only.
    std::unordered_set<std::string> seen, duplicates;
    // Only count names we retained: auxiliary memory is bounded by the cache.
    for (const auto& item : result.items)
        seen.insert(Format::toLower(item.name));
    std::map<std::string, unsigned> counts;
    for (const auto& record : records)
        if (record.name.size() <= 1024 && seen.count(Format::toLower(record.name)))
            ++counts[Format::toLower(record.name)];
    for (auto& item : result.items) {
        if (counts[Format::toLower(item.name)] > 1 || IdentifierResolver::isRowNumber(item.name) ||
            IdentifierResolver::looksLikeUuid(item.name) || item.name[0] == '-') {
            // Keep the display/search name; suggest() selects UUID below.
            duplicates.insert(item.name);
        }
    }
    // Never guess which object an ambiguous name refers to.
    for (auto& item : result.items)
        if (duplicates.count(item.name))
            item.uuidOnly = true;
    return result;
}
} // namespace
void CompletionCache::replaceVms(const std::vector<VmRecord>& r) {
    snapshots_[0] = snapshot(r);
}
void CompletionCache::replaceDesktops(const std::vector<DesktopRecord>& r) {
    snapshots_[1] = snapshot(r);
}
void CompletionCache::replaceTemplates(const std::vector<DesktopRecord>& r) {
    snapshots_[2] = snapshot(r);
}
void CompletionCache::clear() {
    for (auto& s : snapshots_)
        s = CompletionSnapshot{};
}
const CompletionSnapshot& CompletionCache::get(InventoryKind k) const {
    return snapshots_[static_cast<std::size_t>(k)];
}
std::vector<std::string> CompletionCache::suggest(InventoryKind kind,
                                                  const std::string& prefix) const {
    std::vector<std::string> result;
    for (const auto& item : get(kind).items) {
        std::string value;
        if (item.name.compare(0, prefix.size(), prefix) == 0)
            value = item.uuidOnly ? item.uuid : item.name;
        else if (item.uuid.compare(0, prefix.size(), prefix) == 0)
            value = item.uuid;
        if (!value.empty() && std::find(result.begin(), result.end(), value) == result.end())
            result.push_back(value);
        if (result.size() == 20)
            break;
    }
    std::sort(result.begin(), result.end());
    return result;
}
std::string CompletionCache::status() const {
    const char* names[] = {"VM", "Desktop", "Template"};
    std::ostringstream out;
    for (std::size_t i = 0; i < snapshots_.size(); ++i) {
        const auto& s = snapshots_[i];
        out << names[i] << ": ";
        if (!s.loaded)
            out << "not loaded";
        else
            out << s.items.size() << " suggestions, " << s.bytes << " accounted bytes, age "
                << std::chrono::duration_cast<std::chrono::seconds>(
                       std::chrono::steady_clock::now() - s.updated)
                       .count()
                << "s" << (s.limited ? " (limited)" : "");
        out << '\n';
    }
    return out.str();
}
} // namespace pvm
