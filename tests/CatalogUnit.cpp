#include <iostream>
#include <algorithm>
#include <pvm/cli/CommandAliases.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <pvm/cli/SbellCommands.hpp>
#include <pvm/services/PowerActionRunner.hpp>
#include <set>
#include <stdexcept>
using namespace pvm;
namespace {
void check(bool value, const char *label) {
    if (!value)
        throw std::runtime_error(label);
}
} // namespace
int main() {
    try {
        // Construct handlers only. No execute(), token access or live sbell calls.
        SbellClient client("offline-test-token");
        std::set<Words> paths;
        std::set<std::string> backendRoots;
        const std::set<std::string> localRoots = {
            "help",    "commands", "version", "login", "logout", "logs",  "config", "shell",
            "refresh", "enter",    "exit",    "end",   "quit",   "cache", "history", "banner"};
        int powers = 0;
        for (const auto &spec : CommandCatalog::commands()) {
            check(!spec.path.empty() && paths.insert(spec.path).second, "unique catalog path");
            check(spec.minArgs >= 0 && spec.maxArgs >= spec.minArgs, "argument bounds");
            auto args = spec.path;
            if (spec.target)
                args.push_back("1");
            else if (spec.path == Words{"login"})
                args.push_back("test-user");
            else if (spec.path == Words{"logs", "level"})
                args.push_back("debug");
            else if (spec.path == Words{"config", "set"}) {
                args.push_back("logging.level");
                args.push_back("debug");
            }
            check(CommandCatalog::validate(args, true).empty(), "catalog accepts its sample");
            check(CommandCatalog::normalize(args, false) == args, "canonical path remains stable");
            check(!CommandCatalog::help(spec.path, ShellSection::Root, true).empty(),
                  "catalog help");
            if (SbellCommands::exists(spec.path[0])) {
                backendRoots.insert(spec.path[0]);
                check(SbellCommands::create(spec.path[0], client, args) != nullptr,
                      "registered handler construction");
            } else
                check(localRoots.count(spec.path[0]) == 1, "root has known local handler");
            check(spec.power == PowerActionRunner::isPowerAction(spec.path.back()),
                  "power catalog/runner parity");
            if (spec.power) {
                ++powers;
                check(spec.target && spec.minArgs == 1 && spec.maxArgs == 2,
                      "power argument contract");
                for (const char *flag : {"--yes", "-y"}) {
                    auto flagged = args;
                    flagged.push_back(flag);
                    check(CommandCatalog::validate(flagged, true).empty(),
                          "confirmation bypass syntax");
                }
                check(!CommandCatalog::validate(spec.path, true).empty(), "power needs target");
            }
            check(!spec.group.empty() && !spec.shellPaths.empty(), "category metadata");
            for (auto section : {ShellSection::Root, ShellSection::Vm, ShellSection::Vdi,
                                 ShellSection::Template, ShellSection::Setting}) {
                const bool allowed = !spec.cliOnly && (spec.section == ShellSection::Root ||
                                                       spec.section == section);
                check(CommandCatalog::validateSectionVerb(args, section).empty() == allowed,
                      "canonical execution follows scope");
                if (!allowed)
                    continue;
                for (const auto &spelling : spec.shellPaths) {
                    Words local = spelling;
                    local.insert(local.end(), args.begin() + spec.path.size(), args.end());
                    check(CommandCatalog::inSection(local, section) == args,
                          "local/canonical parity");
                    check(CommandCatalog::validateSectionVerb(local, section).empty(),
                          "local sample executes");
                    local.push_back("");
                    if (spec.path != Words{"help"})
                        check(CommandCatalog::complete(local, section, CompletionCache{})
                                  .commandComplete,
                              "completion and execution parity");
                }
            }
            if (spec.target) {
                const auto kind = spec.section == ShellSection::Vm         ? InventoryKind::Vm
                                  : spec.section == ShellSection::Template ? InventoryKind::Template
                                                                           : InventoryKind::Desktop;
                check(spec.targetKind == kind, "section/target family parity");
            }
        }
        check(backendRoots ==
                  std::set<std::string>{"whoami", "cluster", "vms", "vdis", "vm", "vdi"},
              "backend roots represented in catalog");
        check(powers == 18, "six power actions in three families");
        for (const auto &alias : CommandAliases::names()) {
            auto expanded = CommandAliases::expand({alias});
            check(paths.count(expanded) == 1, "alias resolves to catalog entry");
        }
        check(CommandCatalog::inSection({"list"}, ShellSection::Vm) == Words{"vms"},
              "VM section list");
        check(CommandCatalog::inSection({"list"}, ShellSection::Vdi) == Words{"vdis"},
              "VDI section list");
        CompletionCache cache;
        for (auto section : {ShellSection::Root, ShellSection::Vm, ShellSection::Vdi,
                             ShellSection::Template, ShellSection::Setting}) {
            auto logs = CommandCatalog::complete({"logs", ""}, section, cache).values;
            auto config = CommandCatalog::complete({"config", ""}, section, cache).values;
            if (section == ShellSection::Setting) {
                check(logs == Words({"disable", "enable", "level", "status"}),
                      "Setting logging vocabulary");
                check(config == Words({"set", "show"}), "Setting config vocabulary");
                check(CommandCatalog::complete({"logs", "level", ""}, section, cache).values ==
                          Words({"debug", "info"}),
                      "level values");
            } else {
                check(logs == Words{"status"} && config == Words{"show"},
                      "Public read-only vocabulary");
                check(!CommandCatalog::complete({"logs", "level", "debug", ""}, section, cache)
                           .commandComplete,
                      "forbidden command never ready");
            }
            check(CommandCatalog::complete({"do", "logs", ""}, section, cache).values ==
                      Words{"status"},
                  "do stays Public");
            check(CommandCatalog::complete({"help", "logs", "l"}, section, cache).values ==
                      Words{"level"},
                  "help crosses scopes");
        }
        auto root = CommandCatalog::complete({""}, ShellSection::Root, cache).values;
        check(std::find(root.begin(), root.end(), "vm") == root.end(),
              "root has no direct VM completion");
        auto setting = CommandCatalog::complete({""}, ShellSection::Setting, cache).values;
        check(std::find(setting.begin(), setting.end(), "list") == setting.end(),
              "Setting is not an inventory family");
        check(CommandCatalog::complete({"enter", ""}, ShellSection::Root, cache).values ==
                  Words({"setting", "template", "vdi", "vm"}),
              "all navigation destinations");
        check(CommandCatalog::help({}, ShellSection::Root, true).find("  logs enable") ==
                  std::string::npos,
              "root help hides mutations");
        check(CommandCatalog::help({}, ShellSection::Setting, true).find("logging.archives") !=
                  std::string::npos,
              "settings help lists keys");
        for (auto section : {ShellSection::Vm, ShellSection::Vdi, ShellSection::Template,
                             ShellSection::Setting}) {
            auto local = CommandCatalog::help({}, section, true, false, false);
            auto full = CommandCatalog::help({}, section, true);
            check(local.find("PUBLIC COMMANDS") == std::string::npos, "question excludes Public");
            check(full.find("PUBLIC COMMANDS") != std::string::npos, "help includes Public");
            check(local.find("  cluster") == std::string::npos, "no public command rows");
            check(CommandCatalog::help({"cluster"}, section, true, false, false).find("  cluster") != std::string::npos,
                  "targeted help is not filtered by overview policy");
            check(CommandCatalog::help({}, section, true, true, false).find("PUBLIC COMMANDS") != std::string::npos,
                  "commands always lists every category");
        }
        check(CommandCatalog::help({}, ShellSection::Root, true, false, false).find("PUBLIC COMMANDS") != std::string::npos,
              "root question still shows Public");
        check(!SbellCommands::exists("unknown"), "unknown handler absent");
        bool rejected = false;
        try {
            SbellCommands::create("unknown", client, {});
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected, "unknown handler rejected");
        std::cout << "Catalog, factory, section and power contracts passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
