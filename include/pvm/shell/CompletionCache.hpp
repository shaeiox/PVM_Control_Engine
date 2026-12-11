#pragma once
#include <pvm/core/InventorySink.hpp>
#include <array>
#include <chrono>
#include <string>
#include <vector>
namespace pvm {
enum class InventoryKind { Vm, Desktop, Template };
struct CompletionItem {
    std::string name, uuid;
    bool uuidOnly = false;
};
struct CompletionSnapshot {
    std::vector<CompletionItem> items;
    bool loaded = false, limited = false;
    std::size_t bytes = 0;
    std::chrono::steady_clock::time_point updated;
};
class CompletionCache : public InventorySink {
  public:
    static constexpr std::size_t maxEntries = 4096;
    static constexpr std::size_t maxBytes = 512 * 1024; // Per family; never XML.
    void replaceVms(const std::vector<VmRecord>& records) override;
    void replaceDesktops(const std::vector<DesktopRecord>& records) override;
    void replaceTemplates(const std::vector<DesktopRecord>& records) override;
    void clear() override;
    const CompletionSnapshot& get(InventoryKind kind) const;
    std::vector<std::string> suggest(InventoryKind kind, const std::string& prefix) const;
    std::string status() const;

  private:
    std::array<CompletionSnapshot, 3> snapshots_;
};
} // namespace pvm
