#pragma once

#include "BaseCommand.hpp"

#include <string>

using namespace std;

// `vdi start|stop|pause|resume|reset|kill <id> [--yes]` — power actions
// on a single desktop, executed by the shared PowerActionRunner engine
// (sbell's action endpoint accepts the desktop's own uuid as vm_key).
//
// Row numbers and names resolve within the desktop list (scoped,
// matching what `vdis` shows); a UUID-shaped id resolves globally
// across VMs, desktops and templates (ActionTargetResolver), so
// `vdi stop <vm-uuid>` works too. Only the UUID that came back from
// the server is embedded into the sbell params; user input never
// reaches it.
class VDIActionCommand : public BaseCommand {
public:
    // 'action' is one of start/stop/pause/resume/reset/kill,
    // 'id' is the desktop identifier, 'assumeYes' skips the confirmation.
    VDIActionCommand(
        SbellClient& client,
        const string& action,
        const string& id,
        bool assumeYes
    );

    string execute() override;

private:
    string action;
    string id;
    bool assumeYes;
};
