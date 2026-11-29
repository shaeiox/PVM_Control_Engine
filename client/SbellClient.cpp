
#include "SbellClient.hpp"

#include "../utils/Process.hpp"

#include <stdexcept>
#include <string>

using namespace std;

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

    return result.output;
}
