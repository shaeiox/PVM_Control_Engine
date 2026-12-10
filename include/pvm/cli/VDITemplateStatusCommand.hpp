#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vdi template status <number|uuid|name>` — full detail view of a
// single desktop template. The identifier resolves within the template
// list (the same numbering `vdi template` shows). The rendering is
// shared with `vdi status` — a template simply has no owner/zone lines.
class VDITemplateStatusCommand : public BaseCommand {
public:
    VDITemplateStatusCommand(SbellClient& client, const std::string& id);

    std::string execute() override;

private:
    std::string id;
};

}
