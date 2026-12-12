#pragma once

#include <string>

namespace pvm {

// Banner renders the PVM Control Engine startup banner with CloudAvid branding.
//
// The Banner class is a pure rendering utility: it has no dependencies on
// sbell, logging, or the network. It produces a fixed ASCII-art banner string
// that can be printed at shell startup or on demand via the `banner` command.
class Banner {
public:
    // Brief:
    // Returns the full PVM banner as a multi-line string.
    //
    // Algorithm:
    // 1. Returns a static const string containing the ASCII-art PVM logo,
    //    followed by the CloudAvid company name and product subtitle.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A multi-line string with the complete banner.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static std::string render();

    // Brief:
    // Returns a short single-line banner variant.
    //
    // Algorithm:
    // 1. Returns a concise one-line string identifying the product.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - A short one-line banner string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    static std::string renderShort();
};

}
