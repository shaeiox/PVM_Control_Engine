#pragma once

#include "../client/SbellClient.hpp"

#include <string>

using namespace std;

class BaseCommand {
protected:
    SbellClient& client;

public:
    explicit BaseCommand(SbellClient& client)
        : client(client) {}

    virtual ~BaseCommand() = default;

    virtual string execute() = 0;
};