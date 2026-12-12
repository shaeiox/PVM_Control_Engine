#pragma once

#include <string>
#include <pvm/core/PromptReader.hpp>
#include <vector>

namespace pvm {

class LoginCommand {
public:
    // Brief:
    // Handles the `login` command: prompts for a password, authenticates, and saves the token.
    //
    // Algorithm:
    // 1. Checks that args has exactly 2 elements (["login", username]).
    // 2. Shows usage and returns 2 if the argument count is wrong.
    // 3. Reads the password from the prompt reader (hidden input), or falls back to getpass().
    // 4. Clears the getpass buffer after copying.
    // 5. Creates a Login object and calls authenticate(username, password).
    // 6. Saves the returned token via TokenStore::save().
    // 7. Prints "Login successful" and returns 0.
    //
    // Parameters:
    // - args: The argument list; args[0] is "login", args[1] is the username.
    // - prompts: Optional prompt reader for hidden password input (default nullptr).
    //
    // Returns:
    // - 0 on successful login, 2 on usage error.
    //
    // Errors:
    // - May throw std::runtime_error if password reading fails.
    // - May throw from Login::authenticate() on authentication failure.
    // - May throw from TokenStore::save() on token write failure.
    //
    // Side Effects:
    // - Reads a password from the terminal.
    // - Writes the session token to the token file.
    // - Writes "Login successful" to stdout.
    //
    // Dependencies:
    // - Login::authenticate(), TokenStore::save(), PromptReader::readPrompt(),
    //   getpass(), Error::loginUsage(), Error::passwordReadFailed().
    int run(const std::vector<std::string>& args, PromptReader* prompts = nullptr);
};

}
