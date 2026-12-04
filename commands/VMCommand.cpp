#include "VMCommand.hpp"

#include "PowerActionRunner.hpp"
#include "PowerArgs.hpp"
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

    if (PowerActionRunner::isPowerAction(action)) {
        return runPowerAction(action);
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