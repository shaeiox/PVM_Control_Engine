#include <iostream>
#include <string>
#include <stdexcept>
#include <unistd.h>

using namespace std;

#include "auth/Login.hpp"
#include "client/SbellClient.hpp"
#include "commands/WhoAmICommand.hpp"

int main() {
    try {
        string username;

        cout << "Username: ";
        cin >> username;

        char* passwordInput = getpass("Password: ");

        if (passwordInput == nullptr) {
            throw runtime_error("Failed to read password");
        }

        string password = passwordInput;

        // Login
        Login login;

        string token = login.authenticate(
            username,
            password
        );

        cout << "Login successful" << endl;

        // Create client
        SbellClient client(token);

        // Create command
        WhoAmICommand whoami(client);

        // Execute command
        string output = whoami.execute();

        cout << output << endl;
    }
    catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;

        return 1;
    }

    return 0;
}