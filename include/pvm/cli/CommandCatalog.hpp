#pragma once
#include <string>
#include <vector>
#include <pvm/shell/CompletionCache.hpp>
namespace pvm {
using Words = std::vector<std::string>;
enum class ShellSection { Root, Vm, Vdi, Template, Setting };

// Brief:
// Describes one CLI command specification: its path, arguments, validation rules, and help text.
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

// Brief:
// Holds the result of tab-completion: suggested values, a notice message,
// and a command-complete flag.
struct CompletionResult {
    std::vector<std::string> values;
    std::string notice;
    bool commandComplete = false;
};

// Fixed data, not a plugin framework. Help, validation and Tab share this table.
class CommandCatalog {
  public:
    // Brief:
    // Returns the complete command specification table.
    //
    // Algorithm:
    // 1. Builds a static vector of CommandSpec objects on first call.
    // 2. Returns a const reference to the static vector.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A const reference to the vector of all command specs.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None (static initialization on first call).
    //
    // Dependencies:
    // - ShellSection, InventoryKind, CommandSpec construction.
    static const std::vector<CommandSpec> &commands();

    // Brief:
    // Normalizes raw command words: expands aliases, converts -h/--help/-V/--version,
    // and inserts implied "info"/"status" verbs for shorthand forms.
    //
    // Algorithm:
    // 1. Expands aliases (e.g. "vm-status" -> "vm status").
    // 2. Converts -h/--help/? to "help" and -V/--version to "version".
    // 3. If shorthand is allowed:
    //    - `vm <non-keyword>` inserts "info" -> `vm info <non-keyword>`
    //    - `vdi <non-keyword>` inserts "status" -> `vdi status <non-keyword>`
    //    - `vdi template <non-keyword>` inserts "info" -> `vdi template info <non-keyword>`
    //
    // Parameters:
    // - args: The raw argument words.
    // - allowShorthand: Whether to insert implied verbs (default true).
    //
    // Returns:
    // - The normalized argument words.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - CommandAliases::expand(), power().
    static Words normalize(Words args, bool allowShorthand = true);

    // Brief:
    // Resolves words within a given shell section to canonical command path.
    //
    // Algorithm:
    // 1. Normalizes without shorthand.
    // 2. If empty, returns empty.
    // 3. If the first word is "do", drops it and returns the rest.
    // 4. If a direct canonical match exists, returns the args.
    // 5. Otherwise searches specs in the given section for shellPaths that begin with args.
    // 6. On match, maps local shell path to canonical path and returns the result.
    // 7. Returns args unchanged if no match.
    //
    // Parameters:
    // - input: The input words.
    // - section: The shell section to resolve within.
    //
    // Returns:
    // - The resolved canonical words.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - normalize(), match(), commands(), CommandAliases.
    static Words inSection(const Words &args, ShellSection section);

    // Brief:
    // Validates a command argument list for CLI/script mode.
    //
    // Algorithm:
    // 1. Walks through args, building a path and collecting allowed next tokens.
    // 2. Returns an error message when an unknown token is found.
    // 3. For power actions, validates exactly one target and at most one --yes/-y flag.
    // 4. For `logs level`, validates the value is "info" or "debug".
    // 5. For shell `config set`, validates the key and value against allowed lists.
    // 6. Checks minArgs/maxArgs against the remaining argument count.
    //
    // Parameters:
    // - args: The argument words to validate.
    // - shell: Whether validating for interactive shell mode (default false).
    //
    // Returns:
    // - An empty string when valid, or an error message when invalid.
    //
    // Errors:
    // - None (errors are returned as strings).
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - commands(), match(), CommandAliases::names(), unknown(), configKeys(),
    //   configValues(), Error::cliUsage(), Error::incompleteCommand(),
    //   Error::commandUsage(), Error::unknown(), Error::interactiveCommandRequired(),
    //   power().
    static std::string validate(const Words &args, bool shell = false);

    // Brief:
    // Validates a command within a section for interactive shell mode.
    //
    // Algorithm:
    // 1. Returns incompleteCommand if input is empty.
    // 2. Strips a leading "do" and recurses with Root section.
    // 3. Resolves the section and matches a command spec.
    // 4. Rejects cliOnly commands in shell mode.
    // 5. Rejects commands from a different section.
    // 6. Returns unknown command/option errors when no spec matches.
    // 7. Delegates to validate() for full argument validation.
    //
    // Parameters:
    // - input: The input words.
    // - section: The shell section.
    //
    // Returns:
    // - An empty string when valid, or an error message when invalid.
    //
    // Errors:
    // - None (errors are returned as strings).
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - inSection(), match(), scopedPrefix(), validate(), visibleNames(),
    //   unknown(), Error::incompleteCommand(), Error::commandSectionRequired(),
    //   Error::shellAlreadyActive().
    static std::string validateSectionVerb(const Words &args, ShellSection section);

    // Brief:
    // Generates help text for commands, optionally filtered by topic and section.
    //
    // Algorithm:
    // 1. Normalizes the input topic (without shorthand).
    // 2. Strips a leading "do" from the topic.
    // 3. Resolves the topic within the section.
    // 4. Iterates over command sections, emitting matching specs grouped by group name.
    // 5. For each spec, prints the path, arguments, and description.
    // 6. Adds hints about shell-specific behavior, <id> forms, and configuration keys.
    //
    // Parameters:
    // - prefix: The command topic words to filter by (default empty = all).
    // - section: The shell section (default Root).
    // - shell: Whether generating shell-specific help (default false).
    // - allSections: Whether to show all sections (default false).
    // - includePublic: Whether to include public commands in shell help (default true).
    //
    // Returns:
    // - The formatted help text.
    //
    // Errors:
    // - Returns Error::noCommandHelp() when no commands match.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - normalize(), inSection(), commands(), heading(), Error::noCommandHelp().
    static std::string help(const Words &prefix = {}, ShellSection section = ShellSection::Root,
                            bool shell = false, bool allSections = false, bool includePublic = true);

    // Brief:
    // Computes tab-completion suggestions for the given words and section.
    //
    // Algorithm:
    // 1. Normalizes words (without shorthand when more than one word).
    // 2. Handles special cases: "do", "help/?", global options flags.
    // 3. Collects matching command path completions based on the current prefix.
    // 4. Offers aliases when at the start.
    // 5. When a target command is matched, offers inventory name suggestions from the cache.
    // 6. When in Setting section, offers config keys and values.
    // 7. Validates the current input to determine command-complete status.
    // 8. Sorts and returns the result.
    //
    // Parameters:
    // - words: The current input words.
    // - section: The shell section.
    // - cache: The completion cache for inventory names.
    //
    // Returns:
    // - A CompletionResult with suggested values, a notice, and commandComplete flag.
    //
    // Errors:
    // - None (errors are reported via result.notice).
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - completeInput(), commands(), visible(), match(), cache.get(), cache.suggest(),
    //   validateSectionVerb(), configKeys(), configValues().
    static CompletionResult complete(const Words &words, ShellSection section,
                                     const CompletionCache &cache);

    // Brief:
    // Returns the display name of a shell section.
    //
    // Parameters:
    // - section: The ShellSection enum value.
    //
    // Returns:
    // - A const char* string ("vm", "vdi", "template", "setting", or "public").
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static const char *sectionName(ShellSection section);

    // Brief:
    // Returns the prompt string for a shell section.
    //
    // Parameters:
    // - section: The ShellSection enum value.
    //
    // Returns:
    // - "pce> " for Root, or "pce(<section>)> " for other sections.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - sectionName().
    static std::string prompt(ShellSection section);

    // Brief:
    // Returns the canonical command path label for a given word list.
    //
    // Parameters:
    // - canonical: The canonical word list.
    //
    // Returns:
    // - The joined path string, or "unknown" if no spec matches.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - match(), joined().
    static std::string label(const Words &canonical);
};
} // namespace pvm
