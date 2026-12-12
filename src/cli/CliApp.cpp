#include <pvm/core/Error.hpp>
#include <pvm/logging/Logger.hpp>
#include <pvm/cli/CliApp.hpp>

#include <pvm/auth/TokenStore.hpp>
#include <pvm/cli/BannerCommand.hpp>
#include <pvm/sbell/SbellClient.hpp>
#include <pvm/cli/SbellCommands.hpp>

#include <pvm/cli/CommandAliases.hpp>
#include <pvm/cli/HelpCommand.hpp>
#include <pvm/cli/ListCommandsCommand.hpp>
#include <pvm/cli/LoginCommand.hpp>
#include <pvm/cli/VersionCommand.hpp>

#include <iostream>
#include <memory>
#include <vector>

using namespace std;

namespace pvm {

int CliApp::run(int argc, char* argv[]) {
    // argv[0] is the program name; the rest is what the user typed.
    vector<string> args(argv + 1, argv + argc);

    // Shortcuts like `vm-status` expand to their canonical form here,
    // so the rest of the app only ever sees real commands.
    args = CommandAliases::expand(args);

    if (args.empty()) {
        HelpCommand().printUsage();

        return 2;
    }

    const string& name = args[0];

    // Built-in commands

    if (name == "help" || name == "--help" || name == "-h") {
        return HelpCommand().run();
    }

    if (name == "version" || name == "--version" || name == "-V") {
        return VersionCommand().run();
    }

    if (name == "commands") {
        return ListCommandsCommand().run();
    }

    if (name == "login") {
        return LoginCommand().run(args, prompts_);
    }

    if (name == "banner") {
        return BannerCommand().run();
    }

    // sbell commands

    if (SbellCommands::exists(name)) {
        return runSbellCommand(args);
    }

    return unknownCommand(name);
}

int CliApp::runSbellCommand(const vector<string>& args) {
    // Throws "Not logged in" if there is no stored token.
    string token = TokenStore::load();

    SbellClient client(token, queryConcurrency_, inventory_, prompts_);

    // args[0] is the command name; the rest (if any) are passed through so
    // parameterized commands like `vm-info <id>` can use them.
    unique_ptr<BaseCommand> command = SbellCommands::create(
        args[0],
        client,
        args
    );

    LogSpan execution("command.execute", LogLevel::Debug);
    string output = command->execute();
    execution.finish();

    cout << output << endl;

    return 0;
}

int CliApp::unknownCommand(const string& name) {
    Error::show(Error::unknownCliCommand(name));

    HelpCommand().printUsage();

    return 2;
}

}
