#include <pvm/cli/CommandCatalog.hpp>
#include <pvm/cli/CommandAliases.hpp>
#include <algorithm>
#include <sstream>
namespace pvm {
namespace {
bool begins(const Words& words, const Words& prefix) {
    return words.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), words.begin());
}
std::string joined(const Words& words) {
    std::string s;
    for (const auto& w : words) {
        if (!s.empty())
            s += ' ';
        s += w;
    }
    return s;
}
Words sectionPrefix(ShellSection section) {
    if (section == ShellSection::Vm)
        return {"vm"};
    if (section == ShellSection::Vdi)
        return {"vdi"};
    if (section == ShellSection::Template)
        return {"vdi", "template"};
    return {};
}
// Optimal string alignment: adjacent transpositions count as one typo.
// Keywords are short; bounded rows avoid an unbounded fuzzy search.
unsigned distance(const std::string& a, const std::string& b) {
    if (a.size() > 64 || b.size() > 64)
        return 99;
    std::vector<unsigned> older(b.size() + 1), previous(b.size() + 1), next(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j)
        previous[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        next[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            next[j] = std::min(
                {previous[j] + 1, next[j - 1] + 1, previous[j - 1] + (a[i - 1] != b[j - 1])});
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1])
                next[j] = std::min(next[j], older[j - 2] + 1);
        }
        older = previous;
        previous.swap(next);
    }
    return previous.back();
}
std::string unknown(const std::string& word, const Words& allowed, const char* kind) {
    std::vector<std::pair<unsigned, std::string>> ranked;
    bool prefix = false;
    for (const auto& candidate : allowed) {
        bool starts = candidate.compare(0, word.size(), word) == 0;
        auto score = distance(word, candidate);
        if (starts || score <= (candidate.size() <= 3 ? 1u : 2u)) {
            ranked.emplace_back(starts ? 0 : score + 1, candidate);
            prefix = prefix || starts;
        }
    }
    std::sort(ranked.begin(), ranked.end());
    if (prefix)
        ranked.erase(std::remove_if(ranked.begin(), ranked.end(),
                                    [](const auto& r) { return r.first != 0; }),
                     ranked.end());
    std::string result = prefix && ranked.size() > 1 ? "Ambiguous " : "Unknown ";
    result += kind;
    result += ".";
    if (!ranked.empty()) {
        result += " Candidates:";
        for (std::size_t n = 0; n < std::min<std::size_t>(ranked.size(), 5); ++n)
            result += " " + ranked[n].second;
        result += ".";
    }
    return result + " Nothing executed; use the full command or Tab.";
}
const Words& configKeys() {
    static const Words keys = {"logging.enabled", "logging.directory", "logging.level",
                               "logging.max_bytes", "logging.archives"};
    return keys;
}
Words configValues(const std::string& key) {
    if (key == "logging.enabled")
        return {"true", "false"};
    if (key == "logging.level")
        return {"info", "debug"};
    return {};
}
void addUnique(std::vector<std::string>& result, const std::string& value) {
    if (std::find(result.begin(), result.end(), value) == result.end())
        result.push_back(value);
}
const CommandSpec* match(const Words& args) {
    const CommandSpec* found = nullptr;
    for (const auto& spec : CommandCatalog::commands())
        if (begins(args, spec.path) && (!found || spec.path.size() > found->path.size()))
            found = &spec;
    return found;
}
bool power(const std::string& name) {
    return name == "start" || name == "stop" || name == "pause" || name == "resume" ||
           name == "reset" || name == "kill";
}
} // namespace
const std::vector<CommandSpec>& CommandCatalog::commands() {
    static const std::vector<CommandSpec> specs = [] {
        std::vector<CommandSpec> r;
        auto add = [&](Words p, std::string args, std::string desc, int min = 0, int max = 0,
                       bool shell = false) {
            CommandSpec spec;
            spec.path = std::move(p);
            spec.arguments = std::move(args);
            spec.description = std::move(desc);
            spec.minArgs = min;
            spec.maxArgs = max;
            spec.shellOnly = shell;
            r.push_back(std::move(spec));
        };
        add({"help"}, "[command]", "Show contextual help", 0, 4);
        add({"commands"}, "", "List available commands");
        add({"version"}, "", "Show version");
        add({"login"}, "<username>", "Authenticate (password is prompted securely)", 1, 1);
        add({"logout"}, "", "Remove the local token and clear session suggestions");
        add({"whoami"}, "", "Show the remote account");
        add({"cluster"}, "", "Show cluster/node status");
        add({"vms"}, "", "List virtual machines");
        add({"vdis"}, "", "List desktops and template names");
        add({"vm", "status"}, "", "Show status of all VMs");
        add({"vdi", "template"}, "", "List desktop templates");
        for (auto kind : {InventoryKind::Vm, InventoryKind::Desktop, InventoryKind::Template}) {
            Words prefix = kind == InventoryKind::Vm ? Words{"vm"} : Words{"vdi"};
            if (kind == InventoryKind::Template)
                prefix.push_back("template");
            Words detail = prefix;
            detail.push_back(kind == InventoryKind::Desktop ? "status" : "info");
            add(detail, "<number|uuid|name>", "Show one object", 1, 1);
            r.back().target = true;
            r.back().targetKind = kind;
            for (const char* action : {"start", "stop", "pause", "resume", "reset", "kill"}) {
                auto p = prefix;
                p.push_back(action);
                add(p, "<number|uuid|name> [--yes]",
                    "Power action; confirmation required unless --yes", 1, 2);
                r.back().target = true;
                r.back().power = true;
                r.back().targetKind = kind;
            }
        }
        for (const char* op : {"status", "enable", "disable"})
            add({"logs", op}, "", "Inspect/change shared logging settings (changes require root)");
        add({"config", "show"}, "", "Show shared configuration");
        add({"config", "set"}, "<key> <value>", "Change shared logging configuration (root)", 2, 2);
        add({"shell"}, "", "Open the interactive shell (TTY required)");
        for (const char* family : {"vm", "vdi", "template"}) {
            add({"refresh", family}, "", "Refresh completion names without printing inventory", 0,
                0, true);
            add({"enter", family}, "", "Enter a command section; no backend request", 0, 0, true);
        }
        add({"exit"}, "", "Leave one section, or exit at root", 0, 0, true);
        add({"end"}, "", "Return to the root section", 0, 0, true);
        add({"quit"}, "", "Exit the shell", 0, 0, true);
        add({"cache", "status"}, "", "Show local completion inventory age and limits", 0, 0, true);
        add({"history", "clear"}, "", "Clear in-memory history", 0, 0, true);
        return r;
    }();
    return specs;
}
Words CommandCatalog::normalize(Words args, bool allowShorthand) {
    args = CommandAliases::expand(args);
    if (args.empty())
        return args;
    if (args[0] == "-h" || args[0] == "--help" || args[0] == "?")
        args[0] = "help";
    if (args[0] == "-V" || args[0] == "--version")
        args[0] = "version";
    if (!allowShorthand)
        return args;
    if (args.size() == 2 && args[0] == "vm" && args[1] != "status" && args[1] != "info" &&
        !power(args[1]))
        args.insert(args.begin() + 1, "info");
    if (args.size() == 2 && args[0] == "vdi" && args[1] != "status" && args[1] != "template" &&
        !power(args[1]))
        args.insert(args.begin() + 1, "status");
    if (args.size() == 3 && args[0] == "vdi" && args[1] == "template" && args[2] != "info" &&
        !power(args[2]))
        args.insert(args.begin() + 2, "info");
    return args;
}
Words CommandCatalog::inSection(const Words& args, ShellSection section) {
    if (args.empty())
        return args;
    if (args[0] == "do")
        return Words(args.begin() + 1, args.end());
    const std::vector<std::string> global = {"help", "?",     "commands", "enter", "exit",  "end",
                                             "quit", "cache", "history",  "login", "logout"};
    if (section == ShellSection::Root ||
        std::find(global.begin(), global.end(), args[0]) != global.end())
        return args;
    if (args[0] == "refresh") {
        Words r = {"refresh", section == ShellSection::Vm    ? "vm"
                              : section == ShellSection::Vdi ? "vdi"
                                                             : "template"};
        r.insert(r.end(), args.begin() + 1, args.end());
        return r;
    }
    if (args[0] == "list") {
        Words r = section == ShellSection::Vm    ? Words{"vms"}
                  : section == ShellSection::Vdi ? Words{"vdis"}
                                                 : Words{"vdi", "template"};
        r.insert(r.end(), args.begin() + 1, args.end());
        return r;
    }
    auto r = sectionPrefix(section);
    auto local = args;
    if (section == ShellSection::Vdi && local[0] == "info")
        local[0] = "status";
    r.insert(r.end(), local.begin(), local.end());
    return r;
}
std::string CommandCatalog::validate(const Words& args, bool shell) {
    if (args.empty())
        return "Usage: pce <command> [arguments]";
    Words path;
    const CommandSpec* spec = nullptr;
    std::size_t i = 0;
    for (; i < args.size(); ++i) {
        Words allowed;
        for (const auto& c : commands())
            if (begins(c.path, path) && c.path.size() > path.size())
                addUnique(allowed, c.path[path.size()]);
        if (std::find(allowed.begin(), allowed.end(), args[i]) != allowed.end()) {
            path.push_back(args[i]);
            spec = match(path);
            continue;
        }
        if (spec && spec->path == path && spec->maxArgs > 0)
            break;
        if (!allowed.empty()) {
            if (path.empty() && args[i].rfind("-", 0) == 0)
                return unknown(
                    args[i], {"--debug", "--no-log", "--query-concurrency", "--help", "--version"},
                    "option");
            if (path.empty()) {
                for (const auto& alias : CommandAliases::names())
                    addUnique(allowed, alias);
            }
            return unknown(args[i], allowed, "command");
        }
        break;
    }
    if (!spec || spec->path != path)
        return "Incomplete command. Use help for the available subcommands.";
    if (spec->shellOnly && !shell)
        return "This command requires the interactive shell.";
    const auto usage =
        "Usage: " + joined(spec->path) + (spec->arguments.empty() ? "" : " " + spec->arguments);
    auto count = args.size() - i;
    if (spec->power) {
        unsigned targets = 0, flags = 0;
        for (std::size_t j = i; j < args.size(); ++j) {
            if (args[j] == "--yes" || args[j] == "-y")
                ++flags;
            else if (args[j].rfind("-", 0) == 0)
                return unknown(args[j], {"--yes", "-y"}, "option");
            else
                ++targets;
        }
        return targets == 1 && flags <= 1 ? "" : usage;
    }
    if (shell && spec->path == Words{"config", "set"} && count) {
        if (std::find(configKeys().begin(), configKeys().end(), args[i]) == configKeys().end())
            return unknown(args[i], configKeys(), "configuration key");
        if (count >= 2) {
            auto values = configValues(args[i]);
            if (!values.empty() &&
                std::find(values.begin(), values.end(), args[i + 1]) == values.end())
                return unknown(args[i + 1], values, "value");
        }
    }
    if (count < static_cast<std::size_t>(spec->minArgs) ||
        count > static_cast<std::size_t>(spec->maxArgs))
        return usage;
    return {};
}
std::string CommandCatalog::validateSectionVerb(const Words& args, ShellSection section) {
    if (args.empty() || section == ShellSection::Root)
        return {};
    const auto allowed = complete({""}, section, CompletionCache{}).values;
    if (std::find(allowed.begin(), allowed.end(), args[0]) == allowed.end())
        return unknown(args[0], allowed, "command");
    return {};
}
std::string CommandCatalog::help(const Words& prefix, ShellSection section, bool shell) {
    std::ostringstream out;
    out << "Commands" << (section == ShellSection::Root ? "" : " in this section") << ":\n";
    auto base = sectionPrefix(section);
    for (const auto& spec : commands()) {
        if (spec.shellOnly && !shell)
            continue;
        Words shown = spec.path;
        if (section != ShellSection::Root) {
            if (!begins(shown, base) || shown.size() == base.size())
                continue;
            shown.erase(shown.begin(), shown.begin() + base.size());
        }
        if (!begins(shown, prefix) && !begins(prefix, shown))
            continue;
        out << "  " << joined(shown);
        if (!spec.arguments.empty())
            out << ' ' << spec.arguments;
        out << "  - " << spec.description << '\n';
    }
    if (section != ShellSection::Root && prefix.empty())
        out << "  list / refresh  - Display inventory / update local suggestions\n";
    if (shell && prefix.empty())
        out << "  help [command] / ? / <command> ?\n"
            << "  enter vm|vdi|template / exit / end / quit\n"
            << "  do <root-command> / cache status / history clear / login <username> / logout\n"
            << "  Tab completes only local data; enter a full command to execute.\n";
    return out.str();
}
CompletionResult CommandCatalog::complete(const Words& words, ShellSection section,
                                          const CompletionCache& cache) {
    CompletionResult result;
    if (words.empty())
        return result;
    Words args = words.size() > 1 ? normalize(words, false) : words;
    if (args[0] == "do" && args.size() > 1)
        return complete(Words(args.begin() + 1, args.end()), ShellSection::Root, cache);
    if (args[0] == "help" && args.size() > 1)
        return complete(Words(args.begin() + 1, args.end()), section, cache);
    // Global prefixes work identically at root, in sections, and after `do`.
    if ((args[0] == "--debug" || args[0] == "--no-log") && args.size() > 1)
        return complete(Words(args.begin() + 1, args.end()), section, cache);
    if (args[0] == "--query-concurrency" && args.size() > 1) {
        if (args.size() == 2) {
            for (const char* n : {"1", "2", "3", "4", "5", "6"})
                if (std::string(n).compare(0, args[1].size(), args[1]) == 0)
                    result.values.push_back(n);
            if (result.values.empty())
                result.notice = "Expected concurrency value: 1..6.";
            return result;
        }
        if (args[1].size() != 1 || args[1][0] < '1' || args[1][0] > '6') {
            result.notice = "Expected concurrency value: 1..6.";
            return result;
        }
        return complete(Words(args.begin() + 2, args.end()), section, cache);
    }
    if (args.size() == 1 && args[0].rfind("--", 0) == 0) {
        Words flags = {"--debug", "--no-log", "--query-concurrency"};
        if (section == ShellSection::Root) {
            flags.push_back("--help");
            flags.push_back("--version");
        }
        for (const auto& flag : flags)
            if (flag.compare(0, args[0].size(), args[0]) == 0)
                result.values.push_back(flag);
        if (result.values.empty())
            result.notice = unknown(args[0], flags, "option");
        return result;
    }
    if (args.size() == 1 && section != ShellSection::Root) {
        // Section aliases are the only extra vocabulary; ordinary verbs come
        // from the same catalog used by help and validation.
        std::vector<std::string> names = {"list", "refresh", "help",  "enter",   "exit",  "end",
                                          "quit", "do",      "cache", "history", "login", "logout"};
        if (section == ShellSection::Vdi)
            names.push_back("info");
        auto base = sectionPrefix(section);
        for (const auto& spec : commands())
            if (begins(spec.path, base) && spec.path.size() > base.size())
                addUnique(names, spec.path[base.size()]);
        for (const auto& name : names)
            if (name.compare(0, args[0].size(), args[0]) == 0)
                result.values.push_back(name);
        std::sort(result.values.begin(), result.values.end());
        if (result.values.empty())
            result.notice = unknown(args[0], names, "command");
        return result;
    }
    if (args[0] == "enter")
        section = ShellSection::Root;
    args = inSection(args, section);
    std::string partial = args.back();
    Words prefix(args.begin(), args.end() - 1);
    for (const auto& spec : commands()) {
        if (begins(spec.path, prefix) && spec.path.size() > prefix.size()) {
            const auto& next = spec.path[prefix.size()];
            if (next.compare(0, partial.size(), partial) == 0)
                addUnique(result.values, next);
        }
    }
    if (prefix.empty() && section == ShellSection::Root) {
        for (const auto& alias : CommandAliases::names())
            if (alias.compare(0, partial.size(), partial) == 0)
                addUnique(result.values, alias);
    }
    const auto* spec = match(prefix);
    if (spec && spec->target) {
        auto supplied = prefix.size() - spec->path.size();
        bool flagFirst = supplied == 1 && (prefix.back() == "--yes" || prefix.back() == "-y");
        if (supplied == 0 || flagFirst) {
            const auto& snapshot = cache.get(spec->targetKind);
            if (!snapshot.loaded)
                result.notice = "Names are not loaded. Run list or refresh in the target section.";
            else {
                auto names = cache.suggest(spec->targetKind, partial);
                for (const auto& name : names)
                    addUnique(result.values, name);
                if (snapshot.limited || names.size() == 20)
                    result.notice = "Suggestions are limited; type a longer prefix or UUID.";
            }
        }
        if (spec->power && !flagFirst && supplied <= 1 &&
            (supplied == 1 || partial.rfind("-", 0) == 0) &&
            std::string("--yes").compare(0, partial.size(), partial) == 0)
            addUnique(result.values, "--yes");
    }
    if (prefix == Words{"config", "set"}) {
        for (const auto& key : configKeys())
            if (key.compare(0, partial.size(), partial) == 0)
                addUnique(result.values, key);
    }
    if (prefix.size() == 3 && begins(prefix, {"config", "set"})) {
        for (const auto& value : configValues(prefix[2]))
            if (value.compare(0, partial.size(), partial) == 0)
                addUnique(result.values, value);
    }
    // Readiness is syntactic, never a cached existence/authorization check.
    if (partial.empty() && !prefix.empty() && validate(prefix, true).empty()) {
        result.commandComplete = true;
        result.notice = "Command complete. Press Enter to execute.";
    } else if (result.values.empty()) {
        auto error = validate(partial.empty() ? prefix : args, true);
        if (error.empty()) {
            result.commandComplete = true;
            if (!result.notice.empty())
                result.notice += "\n";
            result.notice += "Command complete. Press Enter to execute.";
        } else if (result.notice.empty())
            result.notice = error;
    }
    std::sort(result.values.begin(), result.values.end());
    if (result.values.size() > 20) {
        result.values.resize(20);
        result.notice = "More candidates exist; type a longer prefix.";
    }
    return result;
}
std::string CommandCatalog::prompt(ShellSection section) {
    if (section == ShellSection::Vm)
        return "pce(vm)> ";
    if (section == ShellSection::Vdi)
        return "pce(vdi)> ";
    if (section == ShellSection::Template)
        return "pce(vdi/template)> ";
    return "pce> ";
}
std::string CommandCatalog::label(const Words& args) {
    auto spec = match(args);
    return spec ? joined(spec->path) : "unknown";
}
} // namespace pvm
