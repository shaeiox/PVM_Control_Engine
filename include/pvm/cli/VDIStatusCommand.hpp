#pragma once

#include <pvm/cli/BaseCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <string>

namespace pvm {

// `vdi status <number|uuid|name>` — full detail view of a single desktop.
//
// The identifier resolves within the merged desktop list (the same
// numbering `vdis` shows): row number, full UUID or a prefix of at least
// 8 characters, exact name, then case-insensitive name — the shared
// IdentifierResolver used by the VM commands.
class VDIStatusCommand : public BaseCommand {
public:
    VDIStatusCommand(SbellClient& client, const std::string& id);

    std::string execute() override;

    // Pure formatter (static so tests can drive it without sbell).
    // templateName may be empty — the raw template uuid is shown then.
    static std::string formatDetail(
        const DesktopRecord& d,
        const std::string& templateName
    );

private:
    std::string id;
};

}
