#pragma once
#include <pvm/logging/LogConfig.hpp>
namespace pvm {
// Shared production/test entry point. No alternate config CLI flag or env var.
int runApplication(int argc, char* argv[], const LogSettings& settings = LogSettings());
}
