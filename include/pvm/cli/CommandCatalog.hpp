#pragma once
#include <string>
#include <vector>
#include <pvm/shell/CompletionCache.hpp>
namespace pvm {
using Words = std::vector<std::string>;
enum class ShellSection { Root, Vm, Vdi, Template };
struct CommandSpec {
    Words path;
    std::string arguments, description;
    int minArgs = 0, maxArgs = 0;
    bool target = false, power = false, shellOnly = false;
    InventoryKind targetKind = InventoryKind::Vm;
};
struct CompletionResult {
    std::vector<std::string> values;
    std::string notice;
    bool commandComplete = false;
};
// Fixed data, not a plugin framework. Help, validation and Tab share this table.
class CommandCatalog {
  public:
    static const std::vector<CommandSpec>& commands();
    static Words normalize(Words args, bool allowShorthand = true);
    static Words inSection(const Words& args, ShellSection section);
    static std::string validate(const Words& args, bool shell = false);
    static std::string validateSectionVerb(const Words& args, ShellSection section);
    static std::string help(const Words& prefix = {}, ShellSection section = ShellSection::Root,
                            bool shell = false);
    static CompletionResult complete(const Words& words, ShellSection section,
                                     const CompletionCache& cache);
    static std::string prompt(ShellSection section);
    static std::string label(const Words& canonical);
};
} // namespace pvm
