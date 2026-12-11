#include <pvm/shell/InteractiveShell.hpp>
#include <pvm/shell/LineEditor.hpp>
#include <pvm/shell/InputParser.hpp>
#include <pvm/auth/TokenStore.hpp>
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
    LineEditor editor;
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
    int exitCode = 0;
    while (!quit) {
        auto now = tokenRevision();
        if (now != revision) {
            cache.clear();
            editor.clearHistory();
            revision = now;
        }
        auto complete = [&](const Words& input) {
            auto words = input;
            // The last token is still being edited. Do not consume a complete
            // numeric option value until a space starts the next token.
            if (words.size() >= 2 && words[words.size() - 2] == "--query-concurrency") {
                CompletionResult r;
                for (const char* value : {"1", "2", "3", "4", "5", "6"})
                    if (std::string(value).compare(0, words.back().size(), words.back()) == 0)
                        r.values.push_back(value);
                return r;
            }
            if (words.size() == 1 && words[0].rfind("--", 0) == 0) {
                CompletionResult r;
                for (const char* flag : {"--debug", "--no-log", "--query-concurrency"})
                    if (std::string(flag).compare(0, words[0].size(), words[0]) == 0)
                        r.values.push_back(flag);
                return r;
            }
            auto flags = options;
            if (!parseGlobalOptions(words, flags))
                return CompletionResult{};
            if (words.empty())
                words.push_back("");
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
        auto parsed = InputParser::parse(line.text);
        if (line.state == ReadState::TooLong)
            parsed.error = "Input exceeds 4096 bytes; nothing executed.";
        if (!parsed.error.empty()) {
            executeCommand({"invalid"}, settings, options, [&] {
                std::cerr << parsed.error << '\n';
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
            std::cout << "A command is required after global options.\n";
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
            int code = executeCommand(args, settings, perCommand, [&] {
                if (!error.empty()) {
                    std::cerr << error << '\n';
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
                else if (args[0] == "history")
                    editor.clearHistory();
                return 0;
            });
            if (!code && args[0] != "history")
                editor.remember(line.text);
            continue;
        }
        if (args[0] == "do" && args.size() == 1) {
            std::cout << "Usage: do <root-command>\n";
            continue;
        }
        args = CommandCatalog::inSection(args, section);
        // Section verbs must be exact: 'stpo' must not become a VM name.
        perCommand.exactCommand = !rootCommand;
        bool authentication = args[0] == "login" || args[0] == "logout";
        if (authentication) {
            cache.clear();
            editor.clearHistory();
        }
        int code = executeCommand(args, settings, perCommand);
        if (!code && !authentication)
            editor.remember(line.text);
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
