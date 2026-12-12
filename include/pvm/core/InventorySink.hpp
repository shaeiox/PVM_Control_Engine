#pragma once
#include <pvm/core/VmRecord.hpp>
#include <pvm/core/DesktopRecord.hpp>
#include <vector>

namespace pvm {
// Optional, non-owning observer. Receives already parsed records; never fetches
// data or holds XML. One-shot commands pass no sink.
class InventorySink {
  public:
    // Brief:
    // Virtual destructor for safe polymorphic deletion.
    //
    // Algorithm:
    // - None (default).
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
    // - None.
    //
    // Dependencies:
    // - None.
    virtual ~InventorySink() = default;

    // Brief:
    // Replaces the current VM records with a new list.
    //
    // Algorithm:
    // - Implemented by derived classes. The base interface receives already-parsed records.
    //
    // Parameters:
    // - records: The new list of VM records.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Depends on the derived implementation.
    //
    // Side Effects:
    // - Depends on the derived implementation (typically updates an in-memory cache).
    //
    // Dependencies:
    // - VmRecord.
    virtual void replaceVms(const std::vector<VmRecord>& records) = 0;

    // Brief:
    // Replaces the current desktop records with a new list.
    //
    // Algorithm:
    // - Implemented by derived classes. The base interface receives already-parsed records.
    //
    // Parameters:
    // - records: The new list of desktop records.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Depends on the derived implementation.
    //
    // Side Effects:
    // - Depends on the derived implementation.
    //
    // Dependencies:
    // - DesktopRecord.
    virtual void replaceDesktops(const std::vector<DesktopRecord>& records) = 0;

    // Brief:
    // Replaces the current template records with a new list.
    //
    // Algorithm:
    // - Implemented by derived classes. The base interface receives already-parsed records.
    //
    // Parameters:
    // - records: The new list of template records.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Depends on the derived implementation.
    //
    // Side Effects:
    // - Depends on the derived implementation.
    //
    // Dependencies:
    // - DesktopRecord.
    virtual void replaceTemplates(const std::vector<DesktopRecord>& records) = 0;

    // Brief:
    // Clears all cached inventory records.
    //
    // Algorithm:
    // - Implemented by derived classes.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - Depends on the derived implementation.
    //
    // Side Effects:
    // - Depends on the derived implementation (typically clears an in-memory cache).
    //
    // Dependencies:
    // - None.
    virtual void clear() = 0;
};
} // namespace pvm
