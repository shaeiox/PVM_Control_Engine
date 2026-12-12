#pragma once
#include <string>
#include <vector>
#include <pvm/shell/CompletionCache.hpp>
namespace pvm {
using Words = std::vector<std::string>;
enum class ShellSection { Root, Vm, Vdi, Template, Setting };
struct CommandSpec {
    Words path;                                // Canonical CLI/dispatch path.
    ShellSection section = ShellSection::Root; // Root means Public.
    std::string group;
    std::vector<Words> shellPaths; // Local spellings, including compatibility aliases.
    bool cliOnly = false;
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
    static const std::vector<CommandSpec> &commands();
    static Words normalize(Words args, bool allowShorthand = true);
    static Words inSection(const Words &args, ShellSection section);
    static std::string validate(const Words &args, bool shell = false);
    static std::string validateSectionVerb(const Words &args, ShellSection section);
    // includePublic controls only an unfiltered Shell section overview.
    // Targeted help and the all-category listing remain independent of it.
    static std::string help(const Words &prefix = {}, ShellSection section = ShellSection::Root,
                            bool shell = false, bool allSections = false, bool includePublic = true);
    static CompletionResult complete(const Words &words, ShellSection section,
                                     const CompletionCache &cache);
    static const char *sectionName(ShellSection section);
    static std::string prompt(ShellSection section);
    static std::string label(const Words &canonical);
};
} // namespace pvm
