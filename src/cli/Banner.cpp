#include <pvm/cli/Banner.hpp>

#include <string>

namespace pvm {

std::string Banner::render() {
    return R"(
██████╗  ██╗   ██╗ ███╗   ███╗
██╔══██╗ ██║   ██║ ████╗ ████║
██████╔╝ ██║   ██║ ██╔████╔██║
██╔═══╝  ╚██╗ ██╔╝ ██║╚██╔╝██║
██║       ╚████╔╝  ██║ ╚═╝ ██║
╚═╝        ╚═══╝   ╚═╝     ╚═╝

       CloudAvid · PVM Control Engine Shell
)";
}

std::string Banner::renderShort() {
    return "CloudAvid · PVM Control Engine Shell";
}

} // namespace pvm
