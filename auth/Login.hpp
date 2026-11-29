
#pragma once

#include <string>

using namespace std;

class Login {
public:
    string authenticate(
        const string& username,
        const string& password
    );
};
