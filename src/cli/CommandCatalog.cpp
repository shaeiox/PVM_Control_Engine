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
unsigned distance(const std::string& a, const std::string& b) {
    if (a.size() > 32 || b.size() > 32)
        return 99;
    std::vector<unsigned> previous(b.size() + 1), next(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j)
        previous[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        next[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j)
            next[j] = std::min(
                {previous[j] + 1, next[j - 1] + 1, previous[j - 1] + (a[i - 1] != b[j - 1])});
        previous.swap(next);
    }
    return previous.back();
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
Words CommandCatalog::normalize(Words args) {
    args = CommandAliases::expand(args);
    if (args.empty())
        return args;
    if (args[0] == "-h" || args[0] == "--help" || args[0] == "?")
        args[0] = "help";
    if (args[0] == "-V" || args[0] == "--version")
        args[0] = "version";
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
    const auto* spec = match(args);
    if (spec) {
        if (spec->shellOnly && !shell)
            return "This command requires the interactive shell.";
        auto count = args.size() - spec->path.size();
        if (count >= static_cast<std::size_t>(spec->minArgs) &&
            count <= static_cast<std::size_t>(spec->maxArgs)) {
            if (!spec->power)
                return {};
            std::size_t targets = 0, flags = 0;
            for (std::size_t i = spec->path.size(); i < args.size(); ++i) {
                if (args[i] == "--yes" || args[i] == "-y")
                    ++flags;
                else
                    ++targets;
            }
            if (targets == 1 && flags <= 1)
                return {};
        }
        // A command can also be the parent of deeper commands (vdi template).
        bool deeper = false;
        for (const auto& other : commands())
            if (other.path.size() > spec->path.size() && begins(other.path, args))
                deeper = true;
        if (!deeper)
            return "Usage: " + joined(spec->path) +
                   (spec->arguments.empty() ? "" : " " + spec->arguments);
    }
    Words prefix;
    for (std::size_t i = 0; i < args.size(); ++i) {
        std::vector<std::string> allowed;
        for (const auto& c : commands())
            if ((!c.shellOnly || shell) && begins(c.path, prefix) && c.path.size() > i)
                addUnique(allowed, c.path[i]);
        if (std::find(allowed.begin(), allowed.end(), args[i]) == allowed.end()) {
            std::vector<std::string> hints;
            for (const auto& candidate : allowed)
                if (candidate.compare(0, args[i].size(), args[i]) == 0)
                    hints.push_back(candidate);
            std::string msg = hints.size() > 1 ? "Ambiguous command." : "Unknown command.";
            if (hints.empty())
                for (const auto& candidate : allowed)
                    if (distance(candidate, args[i]) <= 2)
                        hints.push_back(candidate);
            if (!hints.empty()) {
                msg += " Candidates:";
                for (std::size_t n = 0; n < std::min<std::size_t>(hints.size(), 5); ++n)
                    msg += " " + hints[n];
                msg += ". Nothing executed; use the full command or Tab.";
            }
            return msg;
        }
        prefix.push_back(args[i]);
    }
    return "Incomplete command. Use help for the available subcommands.";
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
    Words args = words;
    if (args[0] == "do" && args.size() > 1)
        return complete(Words(args.begin() + 1, args.end()), ShellSection::Root, cache);
    if (args[0] == "help" && args.size() > 1)
        return complete(Words(args.begin() + 1, args.end()), section, cache);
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
        for (const char* key : {"logging.enabled", "logging.directory", "logging.level",
                                "logging.max_bytes", "logging.archives"})
            if (std::string(key).compare(0, partial.size(), partial) == 0)
                result.values.push_back(key);
    }
    if (prefix == Words{"config", "set", "logging.enabled"}) {
        for (const char* value : {"true", "false"})
            if (std::string(value).compare(0, partial.size(), partial) == 0)
                result.values.push_back(value);
    }
    if (prefix == Words{"config", "set", "logging.level"}) {
        for (const char* value : {"info", "debug"})
            if (std::string(value).compare(0, partial.size(), partial) == 0)
                result.values.push_back(value);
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
