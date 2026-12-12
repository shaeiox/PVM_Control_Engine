#include <pvm/shell/CommandHistory.hpp>
#include <pvm/shell/InteractiveShell.hpp>
#include <pvm/shell/LineEditor.hpp>
#include <pvm/shell/InputParser.hpp>
#include <pvm/auth/TokenStore.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/logging/Logger.hpp>
#include <iostream>
#include <signal.h>
namespace pvm {
namespace {
std::string tokenRevision() {
    try {
        return TokenStore::revision();
    } catch (...) {
        return "missing";
    }
}
bool localControl(const std::string& command) {
    return command == "enter" || command == "exit" || command == "end" || command == "quit" ||
           command == "cache" || command == "history";
}
} // namespace
int InteractiveShell::run(const LogSettings& settings, ExecutionOptions options) {
    CommandHistory history;
    LineEditor editor(history);
    CompletionCache cache;
    ShellSection section = ShellSection::Root;
    options.shell = true;
    options.sessionId = Logger::makeId();
    options.inventory = &cache;
    options.prompts = &editor;
    std::string revision = tokenRevision();
    std::cout << "PCE interactive shell. Type help or ?, Tab to complete, quit to leave.\n"
              << "Completion uses local snapshots only; list/refresh loads names.\n";
    recordSessionEvent("shell.started", settings, options);
    bool quit = false;
    bool verifyToken = true, needsLogin = false;
    int exitCode = 0;
    while (!quit) {
        auto now = tokenRevision();
        if (now != revision) {
            cache.clear();
            history.clear();
            revision = now;
            verifyToken = true;
        }
        if (verifyToken && !needsLogin) {
            CommandOutcome outcome;
            int code = executeCommand(
                {"whoami"}, settings, options,
                [&] {
                    SbellClient client(TokenStore::load(), options.queryConcurrency);
                    if (!SbellClient::isSuccess(client.execute("user", "whoami")))
                        throw BackendFailure(Error::sessionProbeFailed());
                    return 0;
                },
                &outcome);
            needsLogin = outcome.authenticationRequired;
            verifyToken = false;
            if (code && !needsLogin) {
                // Unreachable/invalid backend is not evidence of bad credentials.
                // Leave the token intact and exit instead of an automatic retry loop.
                Error::show(Error::sessionValidationFailed());
                exitCode = code;
                break;
            }
        }
        if (needsLogin) {
            cache.clear();
            history.clear();
            section = ShellSection::Root;
            try {
                TokenStore::clear();
                Error::show(Error::loginRequired(), std::cout);
                while (needsLogin) {
                    const auto username = editor.readPrompt("Username: ", false);
                    if (username.empty() || !InputParser::safeText(username)) {
                        Error::show(Error::usernameRequired(), std::cout);
                        continue;
                    }
                    CommandOutcome outcome;
                    int code = executeCommand({"login", username}, settings, options, {}, &outcome);
                    if (code == 129 || code == 130 || code == 143)
                        throw ProcessInterrupted(code - 128);
                    if (outcome.cancelled)
                        throw ActionCancelled();
                    needsLogin = code != 0;
                }
                revision = tokenRevision();
                verifyToken = false; // A successful login has just issued this token.
            } catch (const ActionCancelled&) {
                break;
            } catch (const ProcessInterrupted& e) {
                exitCode = 128 + e.signalNumber;
                break;
            } catch (const std::exception& e) {
                Error::show(Error::localSessionFailure(e.what()));
                exitCode = 1;
                break;
            }
        }
        auto complete = [&](const Words& words) {
            return CommandCatalog::complete(words, section, cache);
        };
        ReadLine line = editor.read(CommandCatalog::prompt(section), complete);
        if (line.state == ReadState::Cancelled)
            continue;
        if (line.state == ReadState::Interrupted) {
            if (line.signal == SIGINT) {
                LineEditor::clearInterrupt();
                continue;
            }
            exitCode = 128 + line.signal;
            break;
        }
        if (line.state == ReadState::End)
            break;
        // Record submitted input once, independent of parse/validation/execution
        // success. Never record the editor's truncated buffer after overflow.
        if (line.state == ReadState::Line)
            history.record(line.text);
        auto parsed = InputParser::parse(line.text);
        if (line.state == ReadState::TooLong)
            parsed.error = Error::inputTooLong();
        if (!parsed.error.empty()) {
            executeCommand({"invalid"}, settings, options, [&] {
                Error::show(parsed.error);
                return 2;
            });
            continue;
        }
        if (parsed.words.empty())
            continue;
        auto args = parsed.words;
        auto perCommand = options;
        if (!parseGlobalOptions(args, perCommand)) {
            executeCommand(parsed.words, settings, options);
            continue;
        }
        if (args.empty()) {
            Error::show(Error::commandRequired(), std::cout);
            continue;
        }
        bool rootCommand = section == ShellSection::Root || args[0] == "do";
        // '?' only acts as contextual help when it was not quoted/escaped.
        bool question = args.back() == "?" && !parsed.quoted.back();
        bool help = args[0] == "help" || args[0] == "?" || args[0] == "commands";
        if (help || question) {
            Words topic;
            if (help && args.size() > 1)
                topic = Words(args.begin() + 1, args.end());
            else if (question && args.size() > 1)
                topic = Words(args.begin(), args.end() - 1);
            executeCommand({"help"}, settings, perCommand, [&] {
                auto helpSection = section;
                if (!topic.empty() && topic[0] == "do") {
                    topic.erase(topic.begin());
                    helpSection = ShellSection::Root;
                }
                if (!topic.empty() && helpSection != ShellSection::Root &&
                    (topic[0] == "list" || topic[0] == "refresh" || topic[0] == "info")) {
                    topic = CommandCatalog::inSection(topic, helpSection);
                    helpSection = ShellSection::Root;
                }
                std::cout << CommandCatalog::help(topic, helpSection, true);
                return 0;
            });
            continue;
        }
        if (localControl(args[0])) {
            auto error = CommandCatalog::validate(args, true);
            executeCommand(args, settings, perCommand, [&] {
                if (!error.empty()) {
                    Error::show(error);
                    return 2;
                }
                if (args[0] == "enter") {
                    section = args[1] == "vm"    ? ShellSection::Vm
                              : args[1] == "vdi" ? ShellSection::Vdi
                                                 : ShellSection::Template;
                } else if (args[0] == "end")
                    section = ShellSection::Root;
                else if (args[0] == "quit")
                    quit = true;
                else if (args[0] == "exit") {
                    if (section == ShellSection::Root)
                        quit = true;
                    else
                        section = section == ShellSection::Template ? ShellSection::Vdi
                                                                    : ShellSection::Root;
                } else if (args[0] == "cache")
                    std::cout << cache.status();
                else if (args[0] == "history") {
                    if (args.size() == 2) history.clear();
                    else history.print(std::cout);
                }
                return 0;
            });
            continue;
        }
        if (args[0] == "do" && args.size() == 1) {
            Error::show(Error::doUsage(), std::cout);
            continue;
        }
        const auto verbError = CommandCatalog::validateSectionVerb(args, section);
        if (!verbError.empty()) {
            executeCommand({"invalid"}, settings, perCommand, [&] {
                Error::show(verbError);
                return 2;
            });
            continue;
        }
        args = CommandCatalog::inSection(args, section);
        // `do` may carry its own prefix flags. Resolve them before deciding
        // history/authentication policy, not only inside the execution engine.
        if (!parseGlobalOptions(args, perCommand) || args.empty()) {
            executeCommand(args, settings, perCommand);
            continue;
        }
        // Section verbs must be exact: 'stpo' must not become a VM name.
        perCommand.exactCommand = !rootCommand;
        bool authentication = args[0] == "login" || args[0] == "logout";
        if (authentication) {
            cache.clear();
            history.clear();
        }
        CommandOutcome outcome;
        int code = executeCommand(args, settings, perCommand, {}, &outcome);
        needsLogin = outcome.authenticationRequired || (args[0] == "logout" && code == 0);
        if (authentication && code == 0)
            revision = tokenRevision();
        if (LineEditor::pendingSignal() == SIGTERM || LineEditor::pendingSignal() == SIGHUP ||
            code == 143 || code == 129) {
            exitCode = code == 143 || code == 129 ? code : 128 + LineEditor::pendingSignal();
            break;
        }
        if (LineEditor::pendingSignal() == SIGINT)
            LineEditor::clearInterrupt();
    }
    cache.clear();
    recordSessionEvent("shell.finished", settings, options);
    return exitCode;
}
} // namespace pvm
