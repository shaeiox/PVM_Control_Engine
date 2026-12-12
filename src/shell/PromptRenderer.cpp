#include <pvm/shell/PromptRenderer.hpp>

#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h>

namespace pvm {

std::string PromptRenderer::render(ShellSection section, bool forceColor) {
    // Build the plain-text prompt first.
    std::string prompt;
    if (section == ShellSection::Root) {
        prompt = "PCE > ";
    } else {
        prompt = "PCE / " + sectionDisplayName(section) + " > ";
    }

    // Color is purely optional presentation; never required for functionality.
    if (!forceColor && !colorSupported()) {
        return prompt;
    }

    // Apply color only when the terminal supports it (or forced for tests).
    const char* green = "\033[32m";  // PCE name
    const char* cyan = "\033[36m";   // section name
    const char* reset = "\033[0m";

    if (section == ShellSection::Root) {
        return colorize("PCE", green) + " > " + reset;
    }

    std::string sectionName = sectionDisplayName(section);
    return colorize("PCE", green) + " / " + colorize(sectionName, cyan) + " > " + reset;
}

bool PromptRenderer::colorSupported() {
    // NO_COLOR disables color per https://no-color.org/
    if (std::getenv("NO_COLOR") != nullptr) {
        return false;
    }

    // TERM=dumb indicates a terminal without color capability.
    const char* term = std::getenv("TERM");
    if (term != nullptr && std::string(term) == "dumb") {
        return false;
    }

    // Only emit ANSI codes when stdout is connected to a real terminal.
    return isatty(STDOUT_FILENO) != 0;
}

std::string PromptRenderer::sectionDisplayName(ShellSection section) {
    switch (section) {
        case ShellSection::Vm:
            return "VM";
        case ShellSection::Vdi:
            return "VDI";
        case ShellSection::Template:
            return "VDI / TEMPLATE";
        case ShellSection::Setting:
            return "SETTING";
        case ShellSection::Root:
        default:
            return "";
    }
}

std::string PromptRenderer::colorize(const std::string& text, const char* ansiCode) {
    return std::string(ansiCode) + text + "\033[0m";
}

} // namespace pvm
