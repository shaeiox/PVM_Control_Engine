#include <pvm/sbell/SbellClient.hpp>

#include <pvm/core/Error.hpp>
#include <pvm/sbell/Constants.hpp>
#include <pvm/sbell/Process.hpp>

#include <stdexcept>
#include <string>

using namespace std;

namespace pvm {

namespace {

// sbell answers this way when it has no valid session for our token.
bool isUnauthorized(const string& output) {
    return output.find("<what>UnAuthorized</what>") != string::npos
        || output.find("<errno>39</errno>") != string::npos;
}

}

SbellClient::SbellClient(const string& token)
    : token(token) {

    if (this->token.empty()) {
        throw runtime_error("Token is empty");
    }
}

string SbellClient::execute(
    const string& module,
    const string& command,
    const string& params
) {
    ProcessResult result = Process::run({
        sbell::kBinary,
        module,
        command,
        params,
        token
    });

    // Process::run reports 127 with no output
    // when the 'sbell' binary itself could not be started.
    if (result.exitCode == 127 && result.output.empty()) {
        throw runtime_error(
            string("'") + sbell::kBinary + "' executable not found in PATH"
        );
    }

    if (isUnauthorized(result.output)) {
        throw SessionExpired();
    }

    return result.output;
}

bool SbellClient::isSuccess(const string& output) {
    return output.find("<status>success</status>") != string::npos;
}

}
