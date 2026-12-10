#include <pvm/cli/VMCommand.hpp>

#include <pvm/services/PowerActionRunner.hpp>
#include <pvm/services/PowerArgs.hpp>
#include <pvm/cli/VMActionCommand.hpp>
#include <pvm/cli/VMInfoCommand.hpp>
#include <pvm/cli/VMStatusCommand.hpp>

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

namespace {

string usage() {
    return "Usage: sbell-client vm "
        "<status|info|start|stop|pause|resume|reset|kill> [id] [--yes]\n"
        "       sbell-client vm <number|uuid|name>";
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
        // The status view is the table of ALL VMs; a single VM in
        // detail is `vm <id>` or `vm info <id>`, so extra arguments
        // here are a mistake, not something to silently ignore.
        if (args.size() != 2) {
            throw runtime_error(
                "Usage: sbell-client vm status"
            );
        }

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

    if (PowerActionRunner::isPowerAction(action)) {
        return runPowerAction(action);
    }

    // Bare identifier shorthand: `vm <number|uuid|name>` is exactly
    // `vm info <...>`. Anything that is not one of the keywords above
    // and is the only remaining argument is treated as a VM id.
    if (args.size() == 2) {
        return VMInfoCommand(client, action).execute();
    }

    throw runtime_error(usage());
}

string VMCommand::runPowerAction(const string& action) {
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
}

}
