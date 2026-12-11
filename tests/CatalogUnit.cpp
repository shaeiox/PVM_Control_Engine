#include <iostream>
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
            "refresh", "enter",    "exit",    "end",   "quit",   "cache", "history"};
        int powers = 0;
        for (const auto &spec : CommandCatalog::commands()) {
            check(!spec.path.empty() && paths.insert(spec.path).second, "unique catalog path");
            check(spec.minArgs >= 0 && spec.maxArgs >= spec.minArgs, "argument bounds");
            auto args = spec.path;
            if (spec.target)
                args.push_back("1");
            else if (spec.path == Words{"login"})
                args.push_back("test-user");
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
            if (spec.path[0] == "vm" || spec.path[0] == "vdi") {
                ShellSection section = spec.path[0] == "vm" ? ShellSection::Vm : ShellSection::Vdi;
                size_t prefix = 1;
                if (spec.path.size() > 1 && spec.path[1] == "template") {
                    section = ShellSection::Template;
                    prefix = 2;
                }
                Words local(args.begin() + prefix, args.end());
                if (local.empty())
                    local = {"list"};
                check(CommandCatalog::validateSectionVerb(local, section).empty(),
                      "section verb known");
                check(CommandCatalog::inSection(local, section) == args,
                      "section/root dispatch parity");
                if (spec.target) {
                    const auto kind = section == ShellSection::Vm         ? InventoryKind::Vm
                                      : section == ShellSection::Template ? InventoryKind::Template
                                                                          : InventoryKind::Desktop;
                    check(spec.targetKind == kind, "section/target family parity");
                }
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
