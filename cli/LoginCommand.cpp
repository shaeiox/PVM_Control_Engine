#include "LoginCommand.hpp"

#include "../auth/Login.hpp"
#include "../auth/TokenStore.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <unistd.h>

using namespace std;

int LoginCommand::run(const vector<string>& args) {
    if (args.size() != 2) {
        cerr << "Usage: sbell-client login <username>" << endl;

        return 2;
    }

    // Hidden input: the password never shows up on argv,
    // in the shell history or in 'ps'.
    char* passwordInput = getpass("Password: ");

    if (passwordInput == nullptr) {
        throw runtime_error("Failed to read password");
    }

    string password = passwordInput;

    // Login
    Login login;

    string token = login.authenticate(
        args[1],
        password
    );

    TokenStore::save(token);

    cout << "Login successful" << endl;

    return 0;
}
