#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// `vm pause|resume|reset|kill|stop|start <id> [--yes]` — power actions
// on a single VM, executed by the shared PowerActionRunner engine.
//
// Row numbers and names resolve within the VM list (scoped, matching
// what `vms` shows); a UUID-shaped id resolves globally across VMs,
// desktops and templates (ActionTargetResolver), so
// `vm stop <desktop-uuid>` works — and the reverse via `vdi <action>`.
// Only the UUID that came back from the server is embedded into the
// sbell params; user input never reaches it.
class VMActionCommand : public BaseCommand {
public:
    // 'action' is one of pause/resume/reset/kill/stop/start,
    // 'id' is the VM identifier, 'assumeYes' skips the confirmation.
    VMActionCommand(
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
