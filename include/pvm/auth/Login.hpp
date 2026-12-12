
#pragma once

#include <string>

namespace pvm {

class Login {
public:
    // Brief:
    // Authenticates a user against the sbell backend and returns a session token.
    //
    // Algorithm:
    // 1. Builds an XML params document containing the escaped username and password.
    // 2. Runs the external `sbell user login` command with those params.
    // 3. If the process exits non-zero, throws with the raw sbell output.
    // 4. Extracts the <status> element from the output; if missing or not "success", throws an error.
    // 5. Extracts the <description> element, which holds the session token.
    // 6. Returns the token string when it is non-empty.
    //
    // Parameters:
    // - username: The user's login name, XML-escaped before being sent.
    // - password: The user's password, XML-escaped before being sent.
    //
    // Returns:
    // - The session token string returned by sbell on successful authentication.
    //
    // Errors:
    // - Throws std::runtime_error if the sbell login process fails, the response has no <status>,
    //   the status is not "success", the <description> element is missing, or the token is empty.
    //
    // Side Effects:
    // - Spawns the external `sbell` process.
    // - Logs an "auth.login" span (does not log the password).
    //
    // Dependencies:
    // - Xml::escape() to safely embed credentials in XML.
    // - Process::run() to execute sbell.
    // - Error::loginProcessFailed(), Error::invalidLoginResponse(), Error::loginTokenMissing(), Error::loginTokenEmpty().
    std::string authenticate(
        const std::string& username,
        const std::string& password
    );
};

}
