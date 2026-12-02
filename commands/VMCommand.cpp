#include "VMCommand.hpp"

#include "VMActionCommand.hpp"
#include "VMInfoCommand.hpp"
#include "VMStatusCommand.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

string usage() {
    return "Usage: sbell-client vm "
        "<status|info|start|stop|pause|resume|reset|kill> [id] [--yes]";
}

// Power actions handled by VMActionCommand.
bool isPowerAction(const string& action) {
    return action == "start"
        || action == "stop"
        || action == "pause"
        || action == "resume"
        || action == "reset"
        || action == "kill";
}

}

VMCommand::VMCommand(
    SbellClient& client,
    const vector<string>& args
)
    : BaseCommand(client),
      args(args) {

}

string VMCommand::execute() {
    if (args.size() < 2) {
        throw runtime_error(usage());
    }

    const string& action = args[1];

    if (action == "status") {
        return VMStatusCommand(client).execute();
    }

    if (action == "info") {
        if (args.size() != 3) {
            throw runtime_error(
                "Usage: sbell-client vm info <number|uuid|name>"
            );
        }

        return VMInfoCommand(client, args[2]).execute();
    }

    if (isPowerAction(action)) {
        return runPowerAction(action);
    }

    throw runtime_error(usage());
}

string VMCommand::runPowerAction(const string& action) {
    bool assumeYes = false;
    string id;

    // Remaining arguments: exactly one VM identifier, optionally with
    // --yes / -y to skip the confirmation of destructive actions.
    for (size_t i = 2; i < args.size(); ++i) {
        const string& arg = args[i];

        if (arg == "--yes" || arg == "-y") {
            assumeYes = true;
        }
        else if (arg.size() > 1 && arg[0] == '-') {
            throw runtime_error(usage());
        }
        else if (id.empty()) {
            id = arg;
        }
        else {
            // More than one identifier.
            throw runtime_error(usage());
        }
    }

    if (id.empty()) {
        throw runtime_error(
            "Usage: sbell-client vm " + action
            + " <number|uuid|name> [--yes]"
        );
    }

    return VMActionCommand(client, action, id, assumeYes).execute();
}
