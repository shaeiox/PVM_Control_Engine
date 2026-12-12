#pragma once

#include <pvm/cli/CommandCatalog.hpp>
#include <string>

namespace pvm {

// PromptRenderer produces the interactive shell prompt string for a given
// shell section. It centralizes all prompt formatting so that the prompt is
// generated in one place and never duplicated across commands or sections.
//
// The prompt follows the format:
//
//   PCE >                  (general shell)
//   PCE / VM >             (VM section)
//   PCE / VDI >            (VDI section)
//
// Color is an optional presentation feature. The renderer detects terminal
// capabilities and falls back to plain ASCII when color is unavailable or
// explicitly disabled. Shell functionality never depends on color support.
class PromptRenderer {
public:
    // Brief:
    // Renders the prompt string for the given shell section.
    //
    // Algorithm:
    // 1. Builds the plain-text prompt: "PCE >" for Root, or
    //    "PCE / <SECTION> >" for an active section.
    // 2. Detects whether color output is supported (TTY, NO_COLOR, TERM).
    // 3. If color is supported, wraps "PCE" in green/cyan, the section name
    //    in blue/cyan, and leaves separators and ">" neutral.
    // 4. Returns the final prompt string (with or without ANSI codes).
    //
    // Parameters:
    // - section: The active ShellSection (Root, Vm, Vdi, Template, Setting).
    // - forceColor: When true, forces color output regardless of terminal
    //   detection. Used for testing color rendering; production callers
    //   should always pass false (default).
    //
    // Returns:
    // - The prompt string, colorized when supported, plain ASCII otherwise.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Reads environment variables (NO_COLOR, TERM) and checks isatty().
    //
    // Dependencies:
    // - ShellSection enum values, sectionName(), isatty(), getenv().
    static std::string render(ShellSection section, bool forceColor = false);

    // Brief:
    // Detects whether ANSI color output should be used on stdout.
    //
    // Algorithm:
    // 1. Returns false when the NO_COLOR environment variable is set.
    // 2. Returns false when TERM=dumb.
    // 3. Returns false when stdout is not connected to a TTY.
    // 4. Returns true otherwise.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - true when ANSI color output is supported.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Reads environment variables and checks isatty().
    //
    // Dependencies:
    // - None.
    static bool colorSupported();

private:
    // Returns the uppercase display name for a shell section.
    static std::string sectionDisplayName(ShellSection section);

    // Wraps text with ANSI SGR color code and reset.
    static std::string colorize(const std::string& text, const char* ansiCode);
};

} // namespace pvm
