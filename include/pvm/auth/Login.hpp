
#pragma once

#include <string>

namespace pvm {

class Login {
public:
    std::string authenticate(
        const std::string& username,
        const std::string& password
    );
};

}
