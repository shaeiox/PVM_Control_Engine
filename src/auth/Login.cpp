#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>

#include <pvm/auth/Login.hpp>

#include <pvm/core/Xml.hpp>
#include <pvm/sbell/Constants.hpp>
#include <pvm/sbell/Process.hpp>

#include <stdexcept>
#include <string>

using namespace std;

namespace pvm {

string Login::authenticate(
    const string& username,
    const string& password
) {
    LogSpan authentication("auth.login", LogLevel::Info);
    string params =
        "<params>"
        "<username>" + Xml::escape(username) + "</username>"
        "<password>" + Xml::escape(password) + "</password>"
        "</params>";

    ProcessResult result = Process::run({
        sbell::kBinary,
        sbell::kModuleUser,
        sbell::kCmdLogin,
        params
    });

    if (result.exitCode != 0) {
        throw runtime_error(
            Error::loginProcessFailed(result.output)
        );
    }

    const string& output = result.output;

    size_t statusStart = output.find("<status>");
    size_t statusEnd = output.find("</status>");

    if (
        statusStart == string::npos ||
        statusEnd == string::npos
    ) {
        throw runtime_error(Error::invalidLoginResponse());
    }

    string status = output.substr(
        statusStart + 8,
        statusEnd - statusStart - 8
    );

    if (status != "success") {
        throw runtime_error(
            Error::loginFailed(output)
        );
    }

    size_t descriptionStart =
        output.find("<description>");

    size_t descriptionEnd =
        output.find("</description>");

    if (
        descriptionStart == string::npos ||
        descriptionEnd == string::npos
    ) {
        throw runtime_error(Error::loginTokenMissing());
    }

    string token = output.substr(
        descriptionStart + 13,
        descriptionEnd - descriptionStart - 13
    );

    if (token.empty()) {
        throw runtime_error(Error::loginTokenEmpty());
    }

    return token;
}

}
