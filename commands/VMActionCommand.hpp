#pragma once

#include "BaseCommand.hpp"

#include <string>

using namespace std;

// `vm pause|resume|reset|kill|stop|start <id> [--yes]` — power actions
// on a single VM, executed by the shared PowerActionRunner engine.
//
// The identifier resolves within the VM list only — desktops have their
// own `vdi <action>` commands. Resolution accepts row number, UUID or
// UUID prefix and names exactly like `vm info`, and only the UUID that
// came back from the server is embedded into the sbell params; user
// input never reaches it.
class VMActionCommand : public BaseCommand {
public:
    // 'action' is one of pause/resume/reset/kill/stop/start,
    // 'id' is the VM identifier, 'assumeYes' skips the confirmation.
    VMActionCommand(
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