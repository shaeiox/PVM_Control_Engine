#pragma once

#include "BaseCommand.hpp"

using namespace std;

class WhoAmICommand : public BaseCommand
{
public:
    using BaseCommand::BaseCommand;

    string execute() override;
};