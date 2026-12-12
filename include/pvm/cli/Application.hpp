#pragma once
#include <pvm/logging/LogConfig.hpp>
namespace pvm {
// Select one-shot execution or a TTY-only shell. Shared production/test entry
// point; no alternate config CLI flag or environment variable.
// Brief:
// Runs the application: either one-shot command execution or the interactive shell.
//
// Algorithm:
// 1. Converts argv to a Words vector.
// 2. Parses global options; when parsing fails, falls back to executeCommand with original args.
// 3. When the command is "shell" or no command is given:
//    - If stdin and stdout are TTYs: runs InteractiveShell::run().
//    - When "shell" was explicitly requested but not a TTY: shows shellRequiresTerminal error and returns 2.
//    - Otherwise: falls through to one-shot execution.
// 4. Otherwise: executes the command via executeCommand().
//
// Parameters:
// - argc: The argument count.
// - argv: The argument vector.
// - settings: The LogSettings for logging configuration (default LogSettings()).
//
// Returns:
// - The exit code from the shell or command execution.
//
// Errors:
// - May throw from executeCommand() or InteractiveShell::run() (caught by main()).
//
// Side Effects:
// - May start the interactive shell (reads stdin, writes stdout).
// - May execute sbell commands.
//
// Dependencies:
// - parseGlobalOptions(), executeCommand(), InteractiveShell::run(),
//   Error::shellRequiresTerminal(), Error::globalOptionsUsage().
int runApplication(int argc, char* argv[], const LogSettings& settings = LogSettings());
}
