#pragma once

#include "BaseCommand.hpp"

#include <string>

using namespace std;

// `vm pause|resume|reset|kill|stop|start <id> [--yes]` — power actions
<<<<<<< HEAD
// on a single VM, run through `sbell vm <action> <params> <token>`.
//
// The identifier resolves exactly like `vm info` (row number, UUID or
// UUID prefix, exact/case-insensitive name) via VMInfoCommand::resolve.
// Only the UUID that came back from the server is embedded into the
// sbell params XML — user input never reaches it.
//
// Destructive actions (kill, reset, stop) ask for confirmation first,
// unless the command was run with --yes / -y.
=======
// on a single VM, executed by the shared PowerActionRunner engine.
//
// Row numbers and names resolve within the VM list (scoped, matching
// what `vms` shows); a UUID-shaped id resolves globally across VMs,
// desktops and templates (ActionTargetResolver), so
// `vm stop <desktop-uuid>` works — and the reverse via `vdi <action>`.
// Only the UUID that came back from the server is embedded into the
// sbell params; user input never reaches it.
>>>>>>> arena/bc9d2222-pvm-control-engine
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
<<<<<<< HEAD
    // True for actions that can damage state and must be confirmed.
    static bool isDestructive(const string& action);

    // Asks "<action> VM #3 'Oracle'? [y/N]" on stdin.
    // Throws "Action aborted." unless the answer is yes/true (EOF counts
    // as no, so scripts must pass --yes).
    void confirm(const string& action, int number, const string& name);

    // Builds the sbell params for this action: start carries the full
    // <vm_start> payload (values fixed for now), the rest just the <vm_key>.
    string buildParams(const string& uuid) const;

=======
>>>>>>> arena/bc9d2222-pvm-control-engine
    string action;
    string id;
    bool assumeYes;
};
