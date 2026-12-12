#include <pvm/cli/BannerCommand.hpp>
#include <pvm/cli/Banner.hpp>

#include <iostream>
#include <string>

using namespace std;

namespace pvm {

int BannerCommand::run() {
    cout << Banner::render();
    return 0;
}

} // namespace pvm
