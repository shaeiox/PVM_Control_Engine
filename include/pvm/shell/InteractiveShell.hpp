#pragma once
#include <pvm/cli/CommandEngine.hpp>
namespace pvm {
class InteractiveShell {
  public:
    static int run(const LogSettings& settings, ExecutionOptions options);
};
} // namespace pvm
