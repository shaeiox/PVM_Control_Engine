#include <pvm/core/Error.hpp>
#include <pvm/cli/LoginCommand.hpp>

#include <pvm/auth/Login.hpp>
#include <pvm/auth/TokenStore.hpp>

#include <iostream>
#include <stdexcept>
#include <string>
#include <unistd.h>

using namespace std;

namespace pvm {

int LoginCommand::run(const vector<string>& args, PromptReader* prompts) {
    if (args.size() != 2) {
        Error::show(Error::loginUsage());

        return 2;
    }

    // Hidden input: the password never shows up on argv,
    // in the shell history or in 'ps'.
    string password;
    if (prompts) password = prompts->readPrompt("Password: ", true);
    else {
        char* input = getpass("Password: ");
        if (!input) throw runtime_error(Error::passwordReadFailed());
        password = input;
        // getpass uses a static buffer; clear its previous contents promptly.
        for (char* p = input; *p; ++p) *p = '\0';
    }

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

}
