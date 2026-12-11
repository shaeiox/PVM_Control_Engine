#pragma once
#include <pvm/logging/LogConfig.hpp>
namespace pvm {
// Select one-shot execution or a TTY-only shell. Shared production/test entry
// point; no alternate config CLI flag or environment variable.
int runApplication(int argc, char* argv[], const LogSettings& settings = LogSettings());
}
