#pragma once
#include <pvm/core/InventorySink.hpp>
#include <array>
#include <chrono>
#include <string>
#include <vector>

namespace pvm {
enum class InventoryKind { Vm, Desktop, Template };

// Brief:
// Holds one completion item: a name and its UUID.
struct CompletionItem {
    std::string name, uuid;
    bool uuidOnly = false;
};

// Brief:
// Holds a snapshot of completion suggestions for one inventory kind.
struct CompletionSnapshot {
    std::vector<CompletionItem> items;
    bool loaded = false, limited = false;
    std::size_t bytes = 0;
    std::chrono::steady_clock::time_point updated;
};

// Brief:
// Caches completion names for VMs, desktops, and templates.
// Implements InventorySink to receive parsed records from sbell queries.
class CompletionCache : public InventorySink {
  public:
    // Maximum number of suggestions per family.
    static constexpr std::size_t maxEntries = 4096;
    // Maximum bytes accounted per family (never XML).
    static constexpr std::size_t maxBytes = 512 * 1024;

    // Brief:
    // Replaces the VM completion snapshot with new records.
    //
    // Algorithm:
    // 1. Builds a snapshot from the VM records via the shared snapshot() helper.
    // 2. Stores it in snapshots_[0].
    //
    // Parameters:
    // - records: The VM records from the inventory.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Replaces the VM completion snapshot.
    //
    // Dependencies:
    // - CompletionCache::snapshot() helper, VmRecord.
    void replaceVms(const std::vector<VmRecord>& records) override;

    // Brief:
    // Replaces the desktop completion snapshot with new records.
    //
    // Algorithm:
    // 1. Builds a snapshot from the desktop records via the shared snapshot() helper.
    // 2. Stores it in snapshots_[1].
    //
    // Parameters:
    // - records: The desktop records from the inventory.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Replaces the desktop completion snapshot.
    //
    // Dependencies:
    // - CompletionCache::snapshot() helper, DesktopRecord.
    void replaceDesktops(const std::vector<DesktopRecord>& records) override;

    // Brief:
    // Replaces the template completion snapshot with new records.
    //
    // Algorithm:
    // 1. Builds a snapshot from the template records via the shared snapshot() helper.
    // 2. Stores it in snapshots_[2].
    //
    // Parameters:
    // - records: The template records from the inventory.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Replaces the template completion snapshot.
    //
    // Dependencies:
    // - CompletionCache::snapshot() helper, DesktopRecord.
    void replaceTemplates(const std::vector<DesktopRecord>& records) override;

    // Brief:
    // Clears all completion snapshots.
    //
    // Algorithm:
    // 1. Resets each snapshot to its default state.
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
    // - Clears all completion snapshots.
    //
    // Dependencies:
    // - None.
    void clear() override;

    // Brief:
    // Returns a const reference to the completion snapshot for a given inventory kind.
    //
    // Parameters:
    // - kind: The inventory kind (Vm, Desktop, or Template).
    //
    // Returns:
    // - A const reference to the CompletionSnapshot.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    const CompletionSnapshot& get(InventoryKind kind) const;

    // Brief:
    // Suggests completion values matching a given prefix.
    //
    // Algorithm:
    // 1. Gets the snapshot for the requested kind.
    // 2. For each item:
    //    - If the item name starts with the prefix, suggests the name (or UUID if uuidOnly).
    //    - Else if the item UUID starts with the prefix, suggests the UUID.
    //    - Deduplicates suggestions.
    //    - Stops after 20 suggestions.
    // 3. Sorts the suggestions and returns them.
    //
    // Parameters:
    // - kind: The inventory kind (Vm, Desktop, or Template).
    // - prefix: The text prefix to match against names or UUIDs.
    //
    // Returns:
    // - A vector of matching suggestion strings (sorted, up to 20).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    std::vector<std::string> suggest(InventoryKind kind, const std::string& prefix) const;

    // Brief:
    // Returns a human-readable status string for all completion snapshots.
    //
    // Algorithm:
    // 1. For each of the three snapshots (VM, Desktop, Template):
    //    - If not loaded, shows "not loaded".
    //    - Otherwise shows item count, bytes, age in seconds, and "(limited)" if applicable.
    // 2. Returns the combined string.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A status string with one line per inventory kind.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - std::chrono::steady_clock.
    std::string status() const;

  private:
    std::array<CompletionSnapshot, 3> snapshots_;
};
} // namespace pvm
