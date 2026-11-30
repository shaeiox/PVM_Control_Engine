#pragma once

#include <string>
#include <vector>

using namespace std;

class LoginCommand {
public:
    // args[0] is "login", args[1] is the username.
    int run(const vector<string>& args);
};
