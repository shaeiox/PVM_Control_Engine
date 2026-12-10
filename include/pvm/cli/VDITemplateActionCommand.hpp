#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vdi template start|stop|pause|resume|reset|kill <id> [--yes]` —
// power actions on a single desktop template, executed by the shared
// PowerActionRunner engine (sbell's action endpoint accepts the
// template's own uuid as vm_key, verified).
//
// Row numbers and names resolve within the template list (scoped,
// matching what `vdi template` shows); a UUID-shaped id resolves
// globally across VMs, desktops and templates (ActionTargetResolver).
// Only the UUID that came back from the server is embedded into the
// sbell params; user input never reaches it.
class VDITemplateActionCommand : public BaseCommand {
public:
    // 'action' is one of start/stop/pause/resume/reset/kill,
    // 'id' is the template identifier, 'assumeYes' skips the
    // confirmation of destructive actions.
    VDITemplateActionCommand(
        SbellClient& client,
        const std::string& action,
        const std::string& id,
        bool assumeYes
    );

    std::string execute() override;

private:
    std::string action;
    std::string id;
    bool assumeYes;
};

}
