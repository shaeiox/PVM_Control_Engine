#pragma once

#include <string>

namespace pvm {

// BannerCommand displays the PVM Control Engine banner with CloudAvid branding.
//
// This is a public command: it does not contact sbell, requires no login,
// and needs no SbellClient. It follows the same pattern as HelpCommand and
// VersionCommand — a standalone command class with no backend dependency.
class BannerCommand {
public:
    // Brief:
    // Prints the PVM banner to stdout.
    //
    // Algorithm:
    // 1. Calls Banner::render() to get the full banner text.
    // 2. Writes the banner text to std::cout.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - 0 on success.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Writes to standard output.
    //
    // Dependencies:
    // - Banner::render(), std::cout.
    int run();
};

}
