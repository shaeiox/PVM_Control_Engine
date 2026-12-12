#include <pvm/core/Error.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <pvm/cli/CommandAliases.hpp>
#include <algorithm>
#include <sstream>
namespace pvm {
namespace {
bool begins(const Words &words, const Words &prefix) {
    return words.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), words.begin());
}
std::string joined(const Words &words) {
    std::string s;
    for (const auto &w : words) {
        if (!s.empty())
            s += ' ';
        s += w;
    }
    return s;
}
// Optimal string alignment: adjacent transpositions count as one typo.
// Keywords are short; bounded rows avoid an unbounded fuzzy search.
unsigned distance(const std::string &a, const std::string &b) {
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
std::string unknown(const std::string &word, const Words &allowed, Error::Subject kind) {
    std::vector<std::pair<unsigned, std::string>> ranked;
    bool prefix = false;
    for (const auto &candidate : allowed) {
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
                                    [](const auto &r) { return r.first != 0; }),
                     ranked.end());
    Words candidates;
    for (const auto &candidate : ranked)
        candidates.push_back(candidate.second);
    return Error::unknownInput(prefix && ranked.size() > 1, kind, candidates);
}
const Words &configKeys() {
    static const Words keys = {"logging.enabled", "logging.directory", "logging.level",
                               "logging.max_bytes", "logging.archives"};
    return keys;
}
Words configValues(const std::string &key) {
    if (key == "logging.enabled")
        return {"true", "false"};
    if (key == "logging.level")
        return {"info", "debug"};
    return {};
}
void addUnique(std::vector<std::string> &result, const std::string &value) {
    if (std::find(result.begin(), result.end(), value) == result.end())
        result.push_back(value);
}

const Words kPowerActions = {"start", "stop", "pause", "resume", "reset", "kill"};
const Words kGlobalOptions = {"--debug", "--no-log", "--query-concurrency",
                              "--help", "--version"};

const CommandSpec *match(const Words &args) {
    const CommandSpec *found = nullptr;
    for (const auto &spec : CommandCatalog::commands())
        if (begins(args, spec.path) && (!found || spec.path.size() > found->path.size()))
            found = &spec;
    return found;
}
bool power(const std::string &name) {
    return std::find(kPowerActions.begin(), kPowerActions.end(), name) != kPowerActions.end();
}
} // namespace
const std::vector<CommandSpec> &CommandCatalog::commands() {
    static const std::vector<CommandSpec> specs = [] {
        std::vector<CommandSpec> r;
        auto add = [&](Words path, std::string arguments, std::string description,
                       const char *group, ShellSection section = ShellSection::Root, int min = 0,
                       int max = 0, bool shellOnly = false, std::vector<Words> local = {}) {
            CommandSpec spec;
            spec.path = std::move(path);
            spec.arguments = std::move(arguments);
            spec.description = std::move(description);
            spec.group = group;
            spec.section = section;
            spec.minArgs = min;
            spec.maxArgs = max;
            spec.shellOnly = shellOnly;
            spec.shellPaths = local.empty() ? std::vector<Words>{spec.path} : std::move(local);
            r.push_back(std::move(spec));
        };
        const auto pub = ShellSection::Root;
        add({"help"}, "[command]", "Show contextual help", "Help", pub, 0, 4);
        add({"commands"}, "", "List all commands grouped by category", "Help");
        add({"version"}, "", "Show application version", "Session");
        add({"whoami"}, "", "Show the authenticated remote account", "Session");
        add({"banner"}, "", "Show the PVM Control Engine banner", "Help", pub);
        add({"login"}, "<username>", "Authenticate; password is prompted securely", "Session", pub,
            1, 1);
        add({"logout"}, "", "Remove the local token and clear session data", "Session");
        add({"cluster"}, "", "Show cluster/node status", "Inspection");
        add({"logs", "status"}, "", "Show logging status and configured level", "Inspection");
        add({"config", "show"}, "", "Show shared configuration", "Inspection");
        add({"cache", "status"}, "", "Show completion cache age, size and limits", "Inspection",
            pub, 0, 0, true);
        add({"history"}, "", "Show submitted commands, including errors", "History", pub, 0, 0,
            true);
        add({"history", "clear"}, "", "Clear in-memory command history", "History", pub, 0, 0,
            true);
        for (auto section :
             {ShellSection::Vm, ShellSection::Vdi, ShellSection::Template, ShellSection::Setting})
            add({"enter", sectionName(section)}, "", "Enter a command section; no backend request",
                "Navigation", pub, 0, 0, true);
        add({"exit"}, "", "Leave one section; exit Shell at root", "Navigation", pub, 0, 0, true);
        add({"end"}, "", "Return directly to the root prompt", "Navigation", pub, 0, 0, true);
        add({"quit"}, "", "Exit the Shell", "Navigation", pub, 0, 0, true);
        add({"shell"}, "", "Open the interactive shell (TTY required)", "Navigation");
        r.back().cliOnly = true;
        for (auto section : {ShellSection::Vm, ShellSection::Vdi, ShellSection::Template}) {
            auto kind = section == ShellSection::Vm    ? InventoryKind::Vm
                        : section == ShellSection::Vdi ? InventoryKind::Desktop
                                                       : InventoryKind::Template;
            Words prefix = section == ShellSection::Vm    ? Words{"vm"}
                           : section == ShellSection::Vdi ? Words{"vdi"}
                                                          : Words{"vdi", "template"};
            Words listing = section == ShellSection::Vm    ? Words{"vms"}
                            : section == ShellSection::Vdi ? Words{"vdis"}
                                                           : prefix;
            const std::string noun = section == ShellSection::Vm    ? "VM"
                                     : section == ShellSection::Vdi ? "desktop"
                                                                    : "template";
            add(listing, "",
                section == ShellSection::Vm    ? "List virtual machines"
                : section == ShellSection::Vdi ? "List desktops and template names"
                                               : "List desktop templates",
                "Inventory", section, 0, 0, false, {{"list"}});
            add({"refresh", sectionName(section)}, "", "Refresh local completion names",
                "Inventory", section, 0, 0, true, {{"refresh"}});
            if (section == ShellSection::Vm)
                add({"vm", "status"}, "", "Show status of all VMs", "Inventory", section, 0, 0,
                    false, {{"status"}});
            auto detail = prefix;
            detail.push_back(section == ShellSection::Vdi ? "status" : "info");
            auto spellings = std::vector<Words>{{"info"}};
            if (section == ShellSection::Vdi)
                spellings.push_back({"status"});
            add(detail, "<number|uuid|name>", "Show details of one " + noun, "Inventory", section,
                1, 1, false, spellings);
            r.back().target = true;
            r.back().targetKind = kind;
            for (const auto &action : kPowerActions) {
                auto path = prefix;
                path.push_back(action);
                std::string verb = action;
                verb[0] = static_cast<char>(verb[0] - 'a' + 'A');
                if (verb == "Kill")
                    verb = "Force-stop";
                add(path, "<number|uuid|name> [--yes]", verb + " a " + noun, "Power", section, 1, 2,
                    false, {{action}});
                r.back().target = true;
                r.back().power = true;
                r.back().targetKind = kind;
            }
        }
        add({"logs", "enable"}, "", "Enable shared logging; requires root", "Logging",
            ShellSection::Setting);
        add({"logs", "disable"}, "", "Disable shared logging; requires root", "Logging",
            ShellSection::Setting);
        add({"logs", "level"}, "<info|debug>", "Set persistent logging level; requires root",
            "Logging", ShellSection::Setting, 1, 1);
        add({"config", "set"}, "<key> <value>", "Change shared configuration; requires root",
            "Configuration", ShellSection::Setting, 2, 2);
        return r;
    }();
    return specs;
}
const char *CommandCatalog::sectionName(ShellSection section) {
    switch (section) {
    case ShellSection::Vm:
        return "vm";
    case ShellSection::Vdi:
        return "vdi";
    case ShellSection::Template:
        return "template";
    case ShellSection::Setting:
        return "setting";
    case ShellSection::Root:
        return "public";
    }
    return "public";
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
Words CommandCatalog::inSection(const Words &input, ShellSection section) {
    auto args = normalize(input, false);
    if (args.empty())
        return args;
    if (args[0] == "do")
        return Words(args.begin() + 1, args.end());
    // Explicit canonical paths retain their identity; scope is checked separately.
    if (match(args))
        return args;
    for (const auto &spec : commands()) {
        if (spec.section != section || section == ShellSection::Root)
            continue;
        for (const auto &path : spec.shellPaths) {
            if (!begins(args, path))
                continue;
            Words result = spec.path;
            result.insert(result.end(), args.begin() + path.size(), args.end());
            return result;
        }
    }
    return args;
}
std::string CommandCatalog::validate(const Words &args, bool shell) {
    if (args.empty())
        return Error::cliUsage();
    Words path;
    const CommandSpec *spec = nullptr;
    std::size_t i = 0;
    for (; i < args.size(); ++i) {
        Words allowed;
        for (const auto &c : commands())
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
                    args[i], kGlobalOptions,
                    Error::Subject::Option);
            if (path.empty()) {
                for (const auto &alias : CommandAliases::names())
                    addUnique(allowed, alias);
            }
            return unknown(args[i], allowed, Error::Subject::Command);
        }
        break;
    }
    if (!spec || spec->path != path)
        return Error::incompleteCommand();
    if (spec->shellOnly && !shell)
        return Error::interactiveCommandRequired();
    const auto usage = Error::commandUsage(joined(spec->path), spec->arguments);
    auto count = args.size() - i;
    if (spec->power) {
        unsigned targets = 0, flags = 0;
        for (std::size_t j = i; j < args.size(); ++j) {
            if (args[j] == "--yes" || args[j] == "-y")
                ++flags;
            else if (args[j].rfind("-", 0) == 0)
                return unknown(args[j], {"--yes", "-y"}, Error::Subject::Option);
            else
                ++targets;
        }
        return targets == 1 && flags <= 1 ? "" : usage;
    }
    if (spec->path == Words{"logs", "level"} && count == 1 && args[i] != "info" &&
        args[i] != "debug")
        return unknown(args[i], {"info", "debug"}, Error::Subject::Value);
    if (shell && spec->path == Words{"config", "set"} && count) {
        if (std::find(configKeys().begin(), configKeys().end(), args[i]) == configKeys().end())
            return unknown(args[i], configKeys(), Error::Subject::ConfigurationKey);
        if (count >= 2) {
            auto values = configValues(args[i]);
            if (!values.empty() &&
                std::find(values.begin(), values.end(), args[i + 1]) == values.end())
                return unknown(args[i + 1], values, Error::Subject::Value);
        }
    }
    if (count < static_cast<std::size_t>(spec->minArgs) ||
        count > static_cast<std::size_t>(spec->maxArgs))
        return usage;
    return {};
}
namespace {
bool visible(const CommandSpec &spec, ShellSection section) {
    return !spec.cliOnly && (spec.section == ShellSection::Root || spec.section == section);
}
Words visibleNames(ShellSection section) {
    Words names{"do"};
    for (const auto &spec : CommandCatalog::commands())
        if (visible(spec, section))
            for (const auto &path : spec.shellPaths)
                addUnique(names, path.front());
    for (const auto &alias : CommandAliases::names()) {
        const auto *spec = match(CommandAliases::expand({alias}));
        if (spec && visible(*spec, section))
            addUnique(names, alias);
    }
    return names;
}
// Longest recognized canonical prefix gives useful scope errors for incomplete
// or mistyped commands too (vdi template must not be classified as VDI).
const CommandSpec *scopedPrefix(const Words &args) {
    const CommandSpec *found = nullptr;
    std::size_t longest = 0;
    for (const auto &spec : CommandCatalog::commands()) {
        std::size_t n = 0;
        while (n < args.size() && n < spec.path.size() && args[n] == spec.path[n])
            ++n;
        if (n > longest) {
            longest = n;
            found = &spec;
        }
    }
    return found;
}
const char *heading(ShellSection section) {
    switch (section) {
    case ShellSection::Vm:
        return "VM COMMANDS";
    case ShellSection::Vdi:
        return "VDI COMMANDS";
    case ShellSection::Template:
        return "TEMPLATE COMMANDS";
    case ShellSection::Setting:
        return "SETTING COMMANDS";
    case ShellSection::Root:
        return "PUBLIC COMMANDS";
    }
    return "PUBLIC COMMANDS";
}
} // namespace
std::string CommandCatalog::validateSectionVerb(const Words &input, ShellSection section) {
    if (input.empty())
        return Error::incompleteCommand();
    if (input[0] == "do")
        return validateSectionVerb(Words(input.begin() + 1, input.end()), ShellSection::Root);
    auto args = inSection(input, section);
    auto spec = match(args);
    if (!spec)
        spec = scopedPrefix(args);
    if (spec && spec->cliOnly)
        return Error::shellAlreadyActive();
    if (spec && spec->section != ShellSection::Root && spec->section != section)
        return Error::commandSectionRequired(sectionName(spec->section));
    if (!spec) {
        if (args[0].rfind("-", 0) == 0)
            return unknown(args[0],
                           kGlobalOptions,
                           Error::Subject::Option);
        return unknown(args[0], visibleNames(section), Error::Subject::Command);
    }
    return validate(args, true);
}
std::string CommandCatalog::help(const Words &input, ShellSection section, bool shell,
                                 bool allSections, bool includePublic) {
    auto topic = normalize(input, false);
    if (!topic.empty() && topic[0] == "do")
        topic.erase(topic.begin());
    if (!topic.empty())
        topic = inSection(topic, section);
    std::ostringstream out;
    bool any = false;
    auto emit = [&](ShellSection category) {
        bool title = false;
        std::string group;
        for (const auto &spec : commands()) {
            if (spec.section != category || (spec.shellOnly && !shell) || (shell && spec.cliOnly))
                continue;
            if (!topic.empty() && !begins(spec.path, topic) && !begins(topic, spec.path))
                continue;
            if (!title) {
                if (any)
                    out << '\n';
                out << heading(category);
                if (shell && category != ShellSection::Root)
                    out << " (enter " << sectionName(category) << ")";
                out << "\n";
                title = any = true;
            }
            if (group != spec.group) {
                group = spec.group;
                out << "\n" << group << "\n";
            }
            const auto paths = shell ? spec.shellPaths : std::vector<Words>{spec.path};
            for (std::size_t i = 0; i < paths.size(); ++i) {
                out << "  " << joined(paths[i]);
                if (!spec.arguments.empty())
                    out << ' ' << spec.arguments;
                out << "  - " << spec.description;
                if (i)
                    out << " (compatibility alias)";
                out << '\n';
            }
        }
    };
    if (shell && !allSections && topic.empty()) {
        if (section != ShellSection::Root)
            emit(section);
        if (section == ShellSection::Root || includePublic)
            emit(ShellSection::Root);
    } else {
        for (auto category : {ShellSection::Root, ShellSection::Vm, ShellSection::Vdi,
                              ShellSection::Template, ShellSection::Setting})
            emit(category);
    }
    if (!any)
        return std::string(Error::noCommandHelp()) + "\n";
    if (shell && topic.empty()) {
        if (!allSections && !includePublic && section != ShellSection::Root)
            out << "\nUse help to also show Public commands; <command> ? shows command help.\n";
        else
            out << "\nHelp: help [command] / ? / <command> ? (never executes the command).\n"
                << "? lists only the current section; help also lists Public commands.\n"
                << "Public commands work directly in every section; do is Public-only.\n"
                << "Specialized commands require entering their section. CLI/script syntax is unchanged.\n";
    }
    if (shell && (allSections || section == ShellSection::Vm || section == ShellSection::Vdi ||
                  section == ShellSection::Template))
        out << "\n<id>: number, UUID or name; quote names containing spaces.\n"
            << "Power actions require confirmation unless --yes is supplied.\n"
            << "Tab uses local snapshots only; list/refresh loads names.\n";
    if (shell && (allSections || section == ShellSection::Setting ||
                  begins(topic, {"logs", "level"}) || begins(topic, {"config", "set"})))
        out << "\nSetting changes require root and apply to subsequent commands/invocations.\n"
            << "logs level info: INFO/WARN/ERROR; debug also includes DEBUG.\n"
            << "Changing level does not enable logging. --debug/--no-log remain temporary "
               "overrides.\n";
    if (begins(topic, {"config", "set"}) ||
        (shell && (allSections || section == ShellSection::Setting)))
        out << "\nConfiguration keys:\n"
            << "  logging.enabled    true|false\n"
            << "  logging.level      info|debug\n"
            << "  logging.directory  Absolute path to a prepared, secure log directory\n"
            << "  logging.max_bytes  16384..1073741824 bytes per file\n"
            << "  logging.archives   0..20 archived files\n";
    return out.str();
}
namespace {
CompletionResult completeInput(const Words &words, ShellSection section,
                               const CompletionCache &cache, bool helpTopics = false) {
    CompletionResult result;
    if (words.empty())
        return result;
    auto args = words.size() > 1 ? CommandCatalog::normalize(words, false) : words;
    if (args[0] == "do" && args.size() > 1)
        return completeInput(Words(args.begin() + 1, args.end()), ShellSection::Root, cache,
                             helpTopics);
    if ((args[0] == "help" || args[0] == "?") && args.size() > 1)
        return completeInput(Words(args.begin() + 1, args.end()), section, cache, true);
    if ((args[0] == "--debug" || args[0] == "--no-log") && args.size() > 1)
        return completeInput(Words(args.begin() + 1, args.end()), section, cache, helpTopics);
    if (args[0] == "--query-concurrency" && args.size() > 1) {
        if (args.size() == 2) {
            for (const char *n : {"1", "2", "3", "4", "5", "6"})
                if (std::string(n).compare(0, args[1].size(), args[1]) == 0)
                    result.values.push_back(n);
            if (result.values.empty())
                result.notice = Error::expectedConcurrency();
            return result;
        }
        if (args[1].size() != 1 || args[1][0] < '1' || args[1][0] > '6') {
            result.notice = Error::expectedConcurrency();
            return result;
        }
        return completeInput(Words(args.begin() + 2, args.end()), section, cache, helpTopics);
    }
    if (args.size() == 1 && args[0].rfind("--", 0) == 0) {
        const Words &flags = kGlobalOptions;
        for (const auto &flag : flags)
            if (flag.compare(0, args[0].size(), args[0]) == 0)
                result.values.push_back(flag);
        if (result.values.empty())
            result.notice = unknown(args[0], flags, Error::Subject::Option);
        return result;
    }
    const std::string partial = args.back();
    const Words prefix(args.begin(), args.end() - 1);
    for (const auto &spec : CommandCatalog::commands()) {
        if (spec.cliOnly || (!helpTopics && !visible(spec, section)))
            continue;
        // Cross-section help offers canonical paths; unqualified local names
        // only make sense in the current section (help info at root is ambiguous).
        std::vector<Words> paths{spec.path};
        if (visible(spec, section))
            paths.insert(paths.end(), spec.shellPaths.begin(), spec.shellPaths.end());
        for (const auto &path : paths) {
            if (begins(path, prefix) && path.size() > prefix.size() &&
                path[prefix.size()].compare(0, partial.size(), partial) == 0)
                addUnique(result.values, path[prefix.size()]);
        }
    }
    if (prefix.empty()) {
        if (std::string("do").compare(0, partial.size(), partial) == 0)
            addUnique(result.values, "do");
        for (const auto &alias : CommandAliases::names()) {
            auto expanded = CommandAliases::expand({alias});
            auto spec = match(expanded);
            if (spec && (helpTopics || visible(*spec, section)) &&
                alias.compare(0, partial.size(), partial) == 0)
                addUnique(result.values, alias);
        }
    }
    if (helpTopics) {
        std::sort(result.values.begin(), result.values.end());
        return result;
    }
    auto canonicalPrefix = CommandCatalog::inSection(prefix, section);
    auto spec = match(canonicalPrefix);
    if (spec && visible(*spec, section) && spec->target) {
        const auto supplied = canonicalPrefix.size() - spec->path.size();
        const bool flagFirst =
            supplied == 1 && (canonicalPrefix.back() == "--yes" || canonicalPrefix.back() == "-y");
        if (supplied == 0 || flagFirst) {
            const auto &snapshot = cache.get(spec->targetKind);
            if (!snapshot.loaded)
                result.notice = Error::completionNamesNotLoaded();
            else {
                auto names = cache.suggest(spec->targetKind, partial);
                for (const auto &name : names)
                    addUnique(result.values, name);
                if (snapshot.limited || names.size() == 20)
                    result.notice = Error::completionSuggestionsLimited();
            }
        }
        if (spec->power && !flagFirst && supplied <= 1 &&
            (supplied == 1 || partial.rfind("-", 0) == 0) &&
            std::string("--yes").compare(0, partial.size(), partial) == 0)
            addUnique(result.values, "--yes");
    }
    auto offer = [&](const Words &values) {
        for (const auto &value : values)
            if (value.compare(0, partial.size(), partial) == 0)
                addUnique(result.values, value);
    };
    if (section == ShellSection::Setting) {
        if (canonicalPrefix == Words{"config", "set"})
            offer(configKeys());
        if (canonicalPrefix.size() == 3 && begins(canonicalPrefix, {"config", "set"}))
            offer(configValues(canonicalPrefix[2]));
        if (canonicalPrefix == Words{"logs", "level"})
            offer({"info", "debug"});
    }
    // Scope and syntax, never cache presence, determine readiness.
    auto candidate = partial.empty() ? prefix : args;
    auto error = CommandCatalog::validateSectionVerb(candidate, section);
    if (error.empty() && (partial.empty() || result.values.empty())) {
        result.commandComplete = true;
        if (!result.notice.empty())
            result.notice += "\n";
        result.notice += Error::completionReady();
    } else if (result.values.empty() && result.notice.empty())
        result.notice = error;
    std::sort(result.values.begin(), result.values.end());
    return result;
}
} // namespace
CompletionResult CommandCatalog::complete(const Words &words, ShellSection section,
                                          const CompletionCache &cache) {
    return completeInput(words, section, cache);
}
std::string CommandCatalog::prompt(ShellSection section) {
    return section == ShellSection::Root ? "pce> "
                                         : std::string("pce(") + sectionName(section) + ")> ";
}
std::string CommandCatalog::label(const Words &canonical) {
    const auto *spec = match(canonical);
    return spec ? joined(spec->path) : "unknown";
}
} // namespace pvm
