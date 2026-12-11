#include <pvm/cli/CommandEngine.hpp>
#include <pvm/cli/CliApp.hpp>
#include <pvm/cli/LoggingCommand.hpp>
#include <pvm/cli/VersionCommand.hpp>
#include <pvm/cli/HelpCommand.hpp>
#include <pvm/auth/TokenStore.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/logging/Logger.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>
#include <pvm/sbell/VdiQuery.hpp>
#include <iostream>
namespace pvm {
namespace {
void prepareLogger(const LogSettings& settings, const ExecutionOptions& options) {
    LogConfig config;
    bool invalid = false;
    try {
        config = settings.load();
    } catch (...) {
        config.enabled = false;
        invalid = true;
    }
    if (options.noLog)
        config.enabled = false;
    if (options.debug)
        config.level = "debug";
    Logger::instance().initialize(config, options.sessionId);
    if (invalid)
        Logger::instance().warning();
}
void clearInventory(const ExecutionOptions& options) {
    if (options.inventory)
        options.inventory->clear();
}
int refresh(const Words& args, const ExecutionOptions& options) {
    SbellClient client(TokenStore::load(), options.queryConcurrency, options.inventory,
                       options.prompts);
    if (args[1] == "vm") {
        auto xml = ObjectsQuery::fetch(client);
        if (!SbellClient::isSuccess(xml))
            throw BackendFailure(xml);
        ObjectsQuery::parseVms(xml, options.inventory);
    } else {
        auto list = args[1] == "vdi" ? VdiQuery::fetchAllDesktops(client)
                                     : VdiQuery::fetchTemplates(client);
        if (!list.failureRaw.empty())
            throw BackendFailure(list.failureRaw);
    }
    std::cout << "Completion inventory refreshed.\n";
    return 0;
}
} // namespace
bool parseGlobalOptions(Words& args, ExecutionOptions& options) {
    while (!args.empty()) {
        if (args[0] == "--no-log" || args[0] == "--debug") {
            if (args[0] == "--no-log")
                options.noLog = true;
            else
                options.debug = true;
            args.erase(args.begin());
        } else if (args[0] == "--query-concurrency") {
            if (args.size() < 2 || args[1].size() != 1 || args[1][0] < '1' || args[1][0] > '6')
                return false;
            options.queryConcurrency = static_cast<std::size_t>(args[1][0] - '0');
            args.erase(args.begin(), args.begin() + 2);
        } else
            break;
    }
    return true;
}
void recordSessionEvent(const char* event, const LogSettings& settings,
                        const ExecutionOptions& options) {
    prepareLogger(settings, options);
    Logger::instance().event(LogLevel::Info, event);
    Logger::instance().close();
}
int executeCommand(Words args, const LogSettings& settings, const ExecutionOptions& defaults,
                   const std::function<int()>& local, CommandOutcome* outcome) {
    if (outcome)
        *outcome = {};
    auto options = defaults;
    bool validOptions = parseGlobalOptions(args, options);
    if (!options.exactCommand)
        args = CommandCatalog::normalize(std::move(args), !options.shell);
    prepareLogger(settings, options);
    LogSpan command("command", LogLevel::Info,
                    {{"command", CommandCatalog::label(args)},
                     {"version", VersionCommand::VERSION},
                     {"query_concurrency", options.queryConcurrency}});
    int code = 1;
    try {
        std::string error;
        if (!validOptions)
            error =
                "Usage: pce [--query-concurrency <1..6>] [--debug|--no-log] <command> [arguments]";
        else if (!local)
            error = CommandCatalog::validate(args, options.shell);
        if (!error.empty()) {
            std::cerr << error << '\n';
            code = 2;
        } else if (local)
            code = local();
        else if (args[0] == "help") {
            if (args.size() == 1)
                code = HelpCommand().run();
            else {
                std::cout << CommandCatalog::help(Words(args.begin() + 1, args.end()));
                code = 0;
            }
        } else if (args[0] == "logs" || args[0] == "config")
            code = LoggingCommand::run(args, settings);
        else if (args[0] == "logout") {
            clearInventory(options);
            TokenStore::clear();
            std::cout << "Local session token removed.\n";
            code = 0;
        } else if (args[0] == "refresh")
            code = refresh(args, options);
        else if (args[0] == "shell") {
            std::cerr << "A shell is already active, or no interactive terminal is available.\n";
            code = 2;
        } else {
            if (args[0] == "login")
                clearInventory(options);
            std::string program = "pce";
            std::vector<char*> pointers{program.data()};
            for (auto& arg : args)
                pointers.push_back(arg.data());
            code = CliApp(options.queryConcurrency, options.inventory, options.prompts)
                       .run(pointers.size(), pointers.data());
        }
        command.finish(code == 0 ? "success" : "failed", {{"exit_code", code}});
    } catch (const ProcessInterrupted& e) {
        clearInventory(options);
        code = 128 + e.signalNumber;
        command.finish("cancelled",
                       {{"exit_code", code}, {"error_type", "signal"}, {"signal", e.signalNumber}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const ActionCancelled& e) {
        if (outcome)
            outcome->cancelled = true;
        command.finish("cancelled", {{"exit_code", 1}, {"error_type", "user_cancelled"}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const TokenUnavailable& e) {
        clearInventory(options);
        if (outcome)
            outcome->authenticationRequired = true;
        command.finish("failed", {{"exit_code", 1}, {"error_type", "token_unavailable"}});
        std::cerr << (options.shell ? "Authentication required.\n" : std::string(e.what()) + "\n");
    } catch (const SessionExpired& e) {
        if (outcome)
            outcome->authenticationRequired = true;
        clearInventory(options);
        command.finish("failed", {{"exit_code", 1}, {"error_type", "unauthorized"}});
        std::cerr << (options.shell ? "Session expired or unauthorized.\n"
                                    : std::string(e.what()) + "\n");
    } catch (const BackendFailure& e) {
        clearInventory(options);
        command.finish("failed", {{"exit_code", 1}, {"error_type", "backend_failure"}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const std::exception& e) {
        clearInventory(options);
        command.finish("failed", {{"exit_code", 1}, {"error_type", "cli_error"}});
        std::cerr << "Error: " << e.what() << '\n';
    }
    Logger::instance().close();
    return code;
}
} // namespace pvm
