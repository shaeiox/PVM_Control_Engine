#pragma once
#include <pvm/core/VmRecord.hpp>
#include <pvm/core/DesktopRecord.hpp>
#include <vector>

namespace pvm {
// Optional, non-owning observer. Receives already parsed records; never fetches
// data or holds XML. One-shot commands pass no sink.
class InventorySink {
  public:
    virtual ~InventorySink() = default;
    virtual void replaceVms(const std::vector<VmRecord>& records) = 0;
    virtual void replaceDesktops(const std::vector<DesktopRecord>& records) = 0;
    virtual void replaceTemplates(const std::vector<DesktopRecord>& records) = 0;
    virtual void clear() = 0;
};
} // namespace pvm
