#include <pvm/core/Error.hpp>

#include <pvm/cli/WhoAmICommand.hpp>

using namespace std;

namespace pvm {

string WhoAmICommand::execute() {
    string response = client.execute(
        "user",
        "whoami"
    );
    if (!SbellClient::isSuccess(response)) throw BackendFailure(response);
    return response;
}

}
