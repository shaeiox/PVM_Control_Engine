#include "VDICommand.hpp"

#include "PowerActionRunner.hpp"
#include "PowerArgs.hpp"
#include "VDIActionCommand.hpp"
#include "VDIStatusCommand.hpp"
#include "VDITemplateCommand.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

string usage() {
    return "Usage: sbell-client vdi "
        "<status|template|start|stop|pause|resume|reset|kill> [id] [--yes]";
}

}

VDICommand::VDICommand(
    SbellClient& client,
    const vector<string>& args
)
    : BaseCommand(client),
      args(args) {

}

string VDICommand::execute() {
    if (args.size() < 2) {
        throw runtime_error(usage());
    }

    const string& subcommand = args[1];

    if (subcommand == "status") {
        if (args.size() != 3) {
            throw runtime_error(
                "Usage: sbell-client vdi status <number|uuid|name>"
            );
        }

        return VDIStatusCommand(client, args[2]).execute();
    }

    if (subcommand == "template") {
        if (args.size() != 2) {
            throw runtime_error(
                "Usage: sbell-client vdi template"
            );
        }

        return VDITemplateCommand(client).execute();
    }

    if (PowerActionRunner::isPowerAction(subcommand)) {
        return runPowerAction(subcommand);
    }

    throw runtime_error(usage());
}

string VDICommand::runPowerAction(const string& action) {
    // Remaining arguments: exactly one desktop identifier, optionally
    // with --yes / -y to skip the confirmation of destructive actions.
    PowerArgs parsed = PowerArgsParser::parse(
        args,
        2,
        usage(),
        "Usage: sbell-client vdi " + action + " <number|uuid|name> [--yes]"
    );

    return VDIActionCommand(
        client,
        action,
        parsed.id,
        parsed.assumeYes
    ).execute();
}