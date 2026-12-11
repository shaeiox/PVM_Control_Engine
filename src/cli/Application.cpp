#include <pvm/cli/Application.hpp>
#include <pvm/cli/CommandEngine.hpp>
#include <pvm/shell/InteractiveShell.hpp>
#include <iostream>
#include <unistd.h>
namespace pvm {
int runApplication(int argc, char* argv[], const LogSettings& settings) {
    Words original(argv + 1, argv + argc), args = original;
    ExecutionOptions options;
    if (!parseGlobalOptions(args, options))
        return executeCommand(original, settings);
    bool requested = args == Words{"shell"};
    if (requested || args.empty()) {
        if (::isatty(STDIN_FILENO) && ::isatty(STDOUT_FILENO))
            return InteractiveShell::run(settings, options);
        if (requested) {
            return executeCommand({"shell"}, settings, options, [] {
                std::cerr << "Interactive shell requires terminal input and output. Use pce "
                             "<command> for scripts.\n";
                return 2;
            });
        }
    }
    return executeCommand(original, settings);
}
} // namespace pvm
