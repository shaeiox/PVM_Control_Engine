
#include "WhoAmICommand.hpp"

using namespace std;

string WhoAmICommand::execute() {
    return client.execute(
        "user",
        "whoami"
    );
}