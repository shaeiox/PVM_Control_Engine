#pragma once

#include <string>

namespace pvm {

// One resolvable object (a VM or a desktop/template): everything the
// identifier matching needs, decoupled from VmRecord/DesktopRecord.
struct Identifiable {
    int number = 0;     // 1-based row number in its list
    std::string name;
    std::string uuid;
};

}
