#pragma once

#include <pvm/cli/BaseCommand.hpp>

namespace pvm {

class WhoAmICommand : public BaseCommand
{
public:
    using BaseCommand::BaseCommand;

    // Brief:
    // Shows the authenticated remote account by calling sbell user whoami.
    //
    // Algorithm:
    // 1. Calls client.execute("user", "whoami").
    // 2. If the response is not successful, throws BackendFailure with the raw response.
    // 3. Returns the raw response string.
    //
    // Parameters:
    // - None (uses the SbellClient from BaseCommand).
    //
    // Returns:
    // - The raw whoami response string from sbell.
    //
    // Errors:
    // - Throws BackendFailure when the response is not successful.
    // - May throw SessionExpired from SbellClient::execute when the session has expired.
    //
    // Side Effects:
    // - Sends a whoami request to the external sbell process.
    //
    // Dependencies:
    // - SbellClient::execute(), SbellClient::isSuccess(), BackendFailure.
    std::string execute() override;
};

}
