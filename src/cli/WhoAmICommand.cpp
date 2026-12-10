
#include <pvm/cli/WhoAmICommand.hpp>

using namespace std;

namespace pvm {

string WhoAmICommand::execute() {
    return client.execute(
        "user",
        "whoami"
    );
}

}
