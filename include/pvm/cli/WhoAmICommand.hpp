#pragma once

#include <pvm/cli/BaseCommand.hpp>

namespace pvm {

class WhoAmICommand : public BaseCommand
{
public:
    using BaseCommand::BaseCommand;

    std::string execute() override;
};

}
