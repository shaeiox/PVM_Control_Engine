
#include <pvm/sbell/SbellClient.hpp>

#include <pvm/sbell/Process.hpp>

#include <stdexcept>
#include <string>

using namespace std;

namespace pvm {

SbellClient::SbellClient(const string& token)
    : token(token) {

    if (this->token.empty()) {
        throw runtime_error("Token is empty");
    }
}

string SbellClient::execute( const string& module,  const string& command,  const string& params ) 
{
    ProcessResult result = Process::run({
        "sbell",
        module,
        command,
        params,
        token
    });

    // Process::run reports 127 with no output
    // when the 'sbell' binary itself could not be started.
    if (result.exitCode == 127 && result.output.empty()) {
        throw runtime_error("'sbell' executable not found in PATH");
    }

    return result.output;
}

bool SbellClient::isUnauthorized(const string& output) {
    return output.find("<what>UnAuthorized</what>") != string::npos
        || output.find("<errno>39</errno>") != string::npos;
}

}
