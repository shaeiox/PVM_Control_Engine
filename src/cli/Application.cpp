#include <pvm/cli/Application.hpp>
#include <pvm/cli/CliApp.hpp>
#include <pvm/cli/CommandAliases.hpp>
#include <pvm/cli/LoggingCommand.hpp>
#include <pvm/cli/SbellCommands.hpp>
#include <pvm/cli/VersionCommand.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/logging/Logger.hpp>
#include <algorithm>
#include <iostream>
#include <vector>

namespace pvm {
namespace {
// Never log raw argv, user-supplied names, XML, credentials, or exception text.
std::string commandLabel(const std::vector<std::string>& args) {
    if (args.empty()) return "none";
    const auto& s = args[0];
    if (s == "vm" || s == "vdi") {
        std::string label = s;
        std::size_t pos = 1;
        if (s == "vdi" && args.size() > 1 && args[1] == "template") {
            label += " template";
            ++pos;
        }
        const std::vector<std::string> operations = {"start", "stop", "pause", "resume", "reset", "kill", "status", "info"};
        if (args.size() > pos && std::find(operations.begin(), operations.end(), args[pos]) != operations.end())
            label += " " + args[pos];
        return label;
    }
    if (SbellCommands::exists(s) || s == "login" || s == "help" || s == "version"
        || s == "commands" || s == "logs" || s == "config") return s;
    if (s == "--help" || s == "-h") return "help";
    if (s == "--version" || s == "-V") return "version";
    return "unknown";
}
}
int runApplication(int argc, char* argv[], const LogSettings& settings) {
    auto& logger = Logger::instance();
    LogConfig config;
    bool configFailed = false;
    try { config = settings.load(); }
    catch (...) { config.enabled = false; configFailed = true; }
    std::vector<std::string> args(argv + 1, argv + argc);
    // Global flags are prefix-only so object names/parameters are untouched.
    std::size_t queryConcurrency = SbellClient::defaultQueryConcurrency;
    bool invalidOptions = false;
    while (!args.empty()) {
        if (args[0] == "--no-log" || args[0] == "--debug") {
            if (args[0] == "--no-log") config.enabled = false;
            else config.level = "debug";
            args.erase(args.begin());
        } else if (args[0] == "--query-concurrency") {
            if (args.size() < 2 || args[1].size() != 1 || args[1][0] < '1' || args[1][0] > '6') {
                invalidOptions = true;
                break;
            }
            queryConcurrency = static_cast<std::size_t>(args[1][0] - '0');
            args.erase(args.begin(), args.begin() + 2);
        } else break;
    }
    args = CommandAliases::expand(args);
    logger.initialize(config);
    if (configFailed) logger.warning();
    LogSpan command("command", LogLevel::Info,
        {{"command", commandLabel(args)}, {"version", VersionCommand::VERSION}, {"query_concurrency", queryConcurrency}});
    int code = 1;
    try {
        if (invalidOptions) {
            std::cerr << "Usage: pce [--query-concurrency <1..6>] [--debug|--no-log] <command> [arguments]\n";
            code = 2;
        } else if (!args.empty() && (args[0] == "logs" || args[0] == "config"))
            code = LoggingCommand::run(args, settings);
        else {
            std::vector<char*> pointers{argv[0]};
            for (auto& arg : args) pointers.push_back(arg.data());
            code = CliApp(queryConcurrency).run(static_cast<int>(pointers.size()), pointers.data());
        }
        command.finish(code == 0 ? "success" : "failed", {{"exit_code", code}});
    } catch (const ProcessInterrupted& e) {
        code = 128 + e.signalNumber;
        command.finish("cancelled", {{"exit_code", code}, {"error_type", "signal"}, {"signal", e.signalNumber}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const ActionCancelled& e) {
        command.finish("cancelled", {{"exit_code", 1}, {"error_type", "user_cancelled"}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const SessionExpired& e) {
        command.finish("failed", {{"exit_code", 1}, {"error_type", "unauthorized"}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const BackendFailure& e) {
        command.finish("failed", {{"exit_code", 1}, {"error_type", "backend_failure"}});
        std::cerr << "Error: " << e.what() << '\n';
    } catch (const std::exception& e) {
        command.finish("failed", {{"exit_code", 1}, {"error_type", "cli_error"}});
        std::cerr << "Error: " << e.what() << '\n';
    }
    logger.close();
    return code;
}
}
