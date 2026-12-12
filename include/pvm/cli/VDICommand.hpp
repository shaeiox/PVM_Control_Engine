#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>
#include <vector>

namespace pvm {

// `vdi <subcommand>` — the entry point for desktop and template management.
//
//   vdi status <id>                          one desktop in detail
//   vdi <id>                                 shorthand for `vdi status <id>`
//   vdi template                             list desktop templates
//   vdi template <id>                        one template in detail
//   vdi template <action> <id> [--yes]       power action on a template
//   vdi start|stop|pause|resume|reset|kill <id> [--yes]
//
// Disambiguation is keyword-first: `vdi <token>` treats the token as an
// id only when it is not one of the keywords above — the same rule
// `vdi template <id>` vs `vdi template <action> <id>` already uses.
//
// Power actions resolve strictly within the desktop list (and template
// actions within the template list) — `vm <action>` keeps resolving
// within the VM list, so a row number always means what the matching
// list view shows. Only a UUID-shaped id crosses families.
//
// 'args' is the full argv-style list: args[0] == "vdi".
class VDICommand : public BaseCommand {
public:
    // Brief:
    // Constructs a VDICommand with a client and the full argument list.
    //
    // Algorithm:
    // 1. Calls BaseCommand(client).
    // 2. Stores the args vector.
    //
    // Parameters:
    // - client: The SbellClient for backend communication.
    // - args: The full argv-style argument list (args[0] == "vdi").
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - BaseCommand.
    VDICommand(SbellClient& client, const std::vector<std::string>& args);

    // Brief:
    // Executes the `vdi` command by dispatching to the appropriate subcommand.
    //
    // Algorithm:
    // 1. Throws a usage error when args has fewer than 2 elements.
    // 2. When args[1] is "status":
    //    - Requires exactly 3 arguments.
    //    - Delegates to VDIStatusCommand with args[2].
    // 3. When args[1] is "template":
    //    - When args has 4 elements and args[2] is "info": delegates to VDITemplateStatusCommand.
    //    - When args has exactly 2 elements: delegates to VDITemplateCommand (list).
    //    - When args has 3 elements and args[2] is not a power action: delegates to VDITemplateStatusCommand.
    //    - Otherwise: delegates to runTemplatePowerAction().
    // 4. When args[1] is a power action: delegates to runPowerAction().
    // 5. When args has exactly 2 elements: treats args[1] as a desktop id and delegates to VDIStatusCommand.
    // 6. Otherwise throws a usage error.
    //
    // Parameters:
    // - None (uses the stored args and client).
    //
    // Returns:
    // - The command output string.
    //
    // Errors:
    // - Throws std::runtime_error with usage info on invalid arguments.
    // - May throw from subcommand execute() methods.
    //
    // Side Effects:
    // - Dispatches to subcommands which communicate with sbell.
    //
    // Dependencies:
    // - VDIStatusCommand, VDITemplateCommand, VDITemplateStatusCommand,
    //   VDIActionCommand, VDITemplateActionCommand, PowerActionRunner,
    //   Error::vdiUsage(), Error::vdiStatusUsage().
    std::string execute() override;

private:
    // Brief:
    // Validates desktop power action arguments and runs VDIActionCommand.
    //
    // Algorithm:
    // 1. Parses args starting at index 2 using PowerArgsParser.
    // 2. Constructs and executes a VDIActionCommand with the parsed action, id, and assumeYes flag.
    //
    // Parameters:
    // - action: The power action name.
    //
    // Returns:
    // - The VDIActionCommand output string.
    //
    // Errors:
    // - May throw from PowerArgsParser::parse() or VDIActionCommand::execute().
    //
    // Side Effects:
    // - Sends a power action request to sbell (via VDIActionCommand).
    //
    // Dependencies:
    // - PowerArgsParser::parse(), VDIActionCommand, Error::powerUsage().
    std::string runPowerAction(const std::string& action);

    // Brief:
    // Validates template power action arguments and runs VDITemplateActionCommand.
    //
    // Algorithm:
    // 1. Takes args[2] as the action.
    // 2. Parses args starting at index 3 using PowerArgsParser.
    // 3. Constructs and executes a VDITemplateActionCommand with the parsed action, id, and assumeYes flag.
    //
    // Parameters:
    // - None (uses the stored args and client).
    //
    // Returns:
    // - The VDITemplateActionCommand output string.
    //
    // Errors:
    // - May throw from PowerArgsParser::parse() or VDITemplateActionCommand::execute().
    //
    // Side Effects:
    // - Sends a power action request to sbell (via VDITemplateActionCommand).
    //
    // Dependencies:
    // - PowerArgsParser::parse(), VDITemplateActionCommand, Error::vdiTemplatePowerUsage().
    std::string runTemplatePowerAction();

    std::vector<std::string> args;
};

}
