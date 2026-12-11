#pragma once

#include <string>
#include <pvm/core/PromptReader.hpp>
#include <vector>

namespace pvm {

class LoginCommand {
public:
    // args[0] is "login", args[1] is the username.
    int run(const std::vector<std::string>& args, PromptReader* prompts = nullptr);
};

}
