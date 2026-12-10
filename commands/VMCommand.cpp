#include "VMCommand.hpp"

<<<<<<< HEAD
=======
#include "PowerActionRunner.hpp"
#include "PowerArgs.hpp"
>>>>>>> arena/bc9d2222-pvm-control-engine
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
<<<<<<< HEAD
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
=======
        "<status|info|start|stop|pause|resume|reset|kill> [id] [--yes]\n"
        "       sbell-client vm <number|uuid|name>";
>>>>>>> arena/bc9d2222-pvm-control-engine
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
<<<<<<< HEAD
=======
        // The status view is the table of ALL VMs; a single VM in
        // detail is `vm <id>` or `vm info <id>`, so extra arguments
        // here are a mistake, not something to silently ignore.
        if (args.size() != 2) {
            throw runtime_error(
                "Usage: sbell-client vm status"
            );
        }

>>>>>>> arena/bc9d2222-pvm-control-engine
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

<<<<<<< HEAD
    if (isPowerAction(action)) {
        return runPowerAction(action);
    }

=======
    if (PowerActionRunner::isPowerAction(action)) {
        return runPowerAction(action);
    }

    // Bare identifier shorthand: `vm <number|uuid|name>` is exactly
    // `vm info <...>`. Anything that is not one of the keywords above
    // and is the only remaining argument is treated as a VM id.
    if (args.size() == 2) {
        return VMInfoCommand(client, action).execute();
    }

>>>>>>> arena/bc9d2222-pvm-control-engine
    throw runtime_error(usage());
}

string VMCommand::runPowerAction(const string& action) {
<<<<<<< HEAD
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
=======
    // Remaining arguments: exactly one VM identifier, optionally with
    // --yes / -y to skip the confirmation of destructive actions.
    PowerArgs parsed = PowerArgsParser::parse(
        args,
        2,
        usage(),
        "Usage: sbell-client vm " + action + " <number|uuid|name> [--yes]"
    );

    return VMActionCommand(
        client,
        action,
        parsed.id,
        parsed.assumeYes
    ).execute();
>>>>>>> arena/bc9d2222-pvm-control-engine
}
