#include <pvm/cli/VDICommand.hpp>

#include <pvm/services/PowerActionRunner.hpp>
#include <pvm/services/PowerArgs.hpp>
#include <pvm/cli/VDIActionCommand.hpp>
#include <pvm/cli/VDIStatusCommand.hpp>
#include <pvm/cli/VDITemplateActionCommand.hpp>
#include <pvm/cli/VDITemplateCommand.hpp>
#include <pvm/cli/VDITemplateStatusCommand.hpp>

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

namespace {

string usage() {
    return "Usage: pce vdi "
        "<status|template|start|stop|pause|resume|reset|kill> [id] [--yes]\n"
        "       pce vdi <number|uuid|name>";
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
                "Usage: pce vdi status <number|uuid|name>"
            );
        }

        return VDIStatusCommand(client, args[2]).execute();
    }

    if (subcommand == "template") {
        if (args.size() == 4 && args[2] == "info") {
            return VDITemplateStatusCommand(client, args[3]).execute();
        }
        // Bare 'template' lists the family.
        if (args.size() == 2) {
            return VDITemplateCommand(client).execute();
        }

        // 'template <id>' (id not an action name) shows the detail view.
        if (args.size() == 3 && !PowerActionRunner::isPowerAction(args[2])) {
            return VDITemplateStatusCommand(client, args[2]).execute();
        }

        // 'template <action> <id> [--yes]' runs a power action.
        return runTemplatePowerAction();
    }

    if (PowerActionRunner::isPowerAction(subcommand)) {
        return runPowerAction(subcommand);
    }

    // Bare identifier shorthand: `vdi <number|uuid|name>` is exactly
    // `vdi status <...>`. Anything that is not one of the keywords
    // above (status / template / the actions) and is the only
    // remaining argument is treated as a desktop id.
    if (args.size() == 2) {
        return VDIStatusCommand(client, subcommand).execute();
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
        "Usage: pce vdi " + action + " <number|uuid|name> [--yes]"
    );

    return VDIActionCommand(
        client,
        action,
        parsed.id,
        parsed.assumeYes
    ).execute();
}

string VDICommand::runTemplatePowerAction() {
    // For `vdi template <action> ...`: args[0] == "vdi", args[1] ==
    // "template", args[2] is the action; the identifier tail starts at
    // index 3.
    const string& action = args[2];

    // Remaining arguments: exactly one template identifier, optionally
    // with --yes / -y to skip the confirmation of destructive actions.
    PowerArgs parsed = PowerArgsParser::parse(
        args,
        3,
        usage(),
        "Usage: pce vdi template "
        "<start|stop|pause|resume|reset|kill> <number|uuid|name> [--yes]"
    );

    return VDITemplateActionCommand(
        client,
        action,
        parsed.id,
        parsed.assumeYes
    ).execute();
}

}
