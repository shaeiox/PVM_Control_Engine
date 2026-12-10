#pragma once

#include <pvm/sbell/SbellClient.hpp>

#include <string>

namespace pvm {

class BaseCommand {
protected:
    SbellClient& client;

public:
    explicit BaseCommand(SbellClient& client)
        : client(client) {}

    virtual ~BaseCommand() = default;

    virtual std::string execute() = 0;
};

}
