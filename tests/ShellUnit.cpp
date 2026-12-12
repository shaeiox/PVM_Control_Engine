#include <pvm/shell/InputParser.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <pvm/shell/CompletionCache.hpp>
#include <pvm/shell/PromptRenderer.hpp>
#include <iostream>
#include <stdexcept>
#include <algorithm>
using namespace pvm;
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
int main() {
    try {
        auto p = InputParser::parse("stop \"Database Server\" --yes");
        check(p.error.empty() && p.words == Words({"stop", "Database Server", "--yes"}), "quotes");
        check(p.quoted[1], "quote provenance");
        check(!InputParser::parse("stop \"broken").error.empty(), "unclosed quotes");
        check(InputParser::parse("stop \"broken", true).error.empty(), "partial quote completion");
        for (auto text : {"vms; quit", "vms | cat", "vms\nquit", "vms\rquit"})
            check(!InputParser::parse(text).error.empty(), "operators/paste rejected");
        check(!InputParser::parse(std::string(4097, 'a')).error.empty(), "line bound");
        for (auto name : {"A B", "A\"B", "A\\B", "雪サーバー", "?", "x;y", "$name"}) {
            auto roundtrip = InputParser::parse(InputParser::quote(name));
            check(roundtrip.error.empty() && roundtrip.words == Words{name}, "quote roundtrip");
        }
        check(!InputParser::safeText("bad\033[0m"), "escape safety");
        check(!InputParser::safeText(std::string("\xc0\xaf", 2)), "UTF8 validation");
        check(CommandCatalog::validate({"vm", "stop"}, true).find("Usage") != std::string::npos,
              "required id");
        check(!CommandCatalog::validate({"vm", "sta"}, true).empty(), "no prefix execution");
        check(!CommandCatalog::validate({"vm", "stpo", "1"}, true).empty(), "no typo execution");
        check(CommandCatalog::normalize({"vm", "Oracle"}) == Words({"vm", "info", "Oracle"}),
              "old shorthand");
        check(CommandCatalog::inSection({"stop", "1"}, ShellSection::Vm) ==
                  Words({"vm", "stop", "1"}),
              "local translation");
        check(CommandCatalog::inSection({"do", "vdis"}, ShellSection::Vm) == Words{"vdis"},
              "absolute command");
        check(CommandCatalog::inSection({"list"}, ShellSection::Template) ==
                  Words({"vdi", "template"}),
              "template list");
        check(CommandCatalog::normalize({"vm", "stpo"}, false) == Words({"vm", "stpo"}),
              "interactive commands do not reinterpret typos as names");
        for (const auto& words : std::vector<Words>{{"vm", "stpo"},
                                                    {"vdi", "template", "strta", "1"},
                                                    {"vm", "stop", "1", "--yse"},
                                                    {"config", "set", "logging.levle", "debug"}})
            check(CommandCatalog::validate(words, true).find("Candidates:") != std::string::npos,
                  "contextual spelling hints");
        check(CommandCatalog::validate({"vm", "stop", "1", "--yes"}, true).empty(), "power syntax");
        check(!CommandCatalog::validate({"vm", "stop", "--yes"}, true).empty(),
              "flag is not a target");
        check(!CommandCatalog::validate({"vm", "stop", "1", "2"}, true).empty(),
              "extra target rejected");
        check(CommandCatalog::validate({"vm", "info", "stpo"}, true).empty(),
              "literal name not corrected");
        CompletionCache cache;
        check(CommandCatalog::complete({"stop", "1", ""}, ShellSection::Vm, cache).commandComplete,
              "power readiness is syntactic");
        check(CommandCatalog::complete({"version", ""}, ShellSection::Root, cache).commandComplete,
              "complete command notice");
        check(!CommandCatalog::complete({"stop", ""}, ShellSection::Vm, cache).commandComplete,
              "required argument not complete");
        check(CommandCatalog::complete({"do", "--debug", "ver"}, ShellSection::Vm, cache).values ==
                  Words{"version"},
              "root prefix completion inside section");
        check(CommandCatalog::complete({"vm-inf"}, ShellSection::Vm, cache).values ==
                  Words{"vm-info"},
              "alias completion preserves alias token");

        check(!CommandCatalog::complete({"stop", "D"}, ShellSection::Vm, cache).notice.empty(),
              "cold cache notice");
        std::vector<VmRecord> vms(3);
        vms[0].name = "Database Server";
        vms[0].uuid = "11111111-1111-1111-1111-111111111111";
        vms[1].name = "Duplicate";
        vms[1].uuid = "22222222-2222-2222-2222-222222222222";
        vms[2].name = "duplicate";
        vms[2].uuid = "33333333-3333-3333-3333-333333333333";
        cache.replaceVms(vms);
        check(cache.suggest(InventoryKind::Vm, "Data") == Words{"Database Server"}, "cached name");
        check(cache.suggest(InventoryKind::Vm, "Dup") == Words{vms[1].uuid},
              "ambiguous name uses UUID");
        check(CommandCatalog::complete({"info", "Data"}, ShellSection::Vm, cache).values ==
                  Words{"Database Server"},
              "target completion");
        auto many = vms;
        for (unsigned i = 0; i < 10000; ++i) {
            auto vm = vms[0];
            vm.name = "VM-" + std::to_string(i);
            many.push_back(vm);
        }
        cache.replaceVms(many);
        check(cache.get(InventoryKind::Vm).limited, "snapshot truncated flag");
        check(cache.get(InventoryKind::Vm).items.size() <= 4096, "entry cap");
        check(cache.get(InventoryKind::Vm).bytes <= 512 * 1024, "byte cap");
        check(cache.suggest(InventoryKind::Vm, "").size() <= 20, "suggestion cap");
        cache.replaceVms({});
        check(cache.get(InventoryKind::Vm).loaded && cache.get(InventoryKind::Vm).items.empty(),
              "empty refresh replaces");
        cache.clear();

        // PromptRenderer tests.
        check(PromptRenderer::render(ShellSection::Root) == "PCE > ",
              "root prompt plain");
        check(PromptRenderer::render(ShellSection::Vm) == "PCE / VM > ",
              "vm prompt plain");
        check(PromptRenderer::render(ShellSection::Vdi) == "PCE / VDI > ",
              "vdi prompt plain");
        check(PromptRenderer::render(ShellSection::Template) ==
                  "PCE / VDI / TEMPLATE > ",
              "template prompt plain");
        check(PromptRenderer::render(ShellSection::Setting) ==
                  "PCE / SETTING > ",
              "setting prompt plain");

        // PromptRenderer color tests: force color to verify ANSI codes.
        auto rootColor = PromptRenderer::render(ShellSection::Root, true);
        check(rootColor.find("\033[32mPCE\033[0m > ") != std::string::npos,
              "root prompt color");
        auto vmColor = PromptRenderer::render(ShellSection::Vm, true);
        check(vmColor.find("\033[32mPCE\033[0m / \033[36mVM\033[0m > ") != std::string::npos,
              "vm prompt color");

        std::cout << "Shell parser/catalog/cache tests passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
