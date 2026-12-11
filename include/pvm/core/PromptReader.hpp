#pragma once
#include <string>
namespace pvm {
class PromptReader {
  public:
    virtual ~PromptReader() = default;
    virtual std::string readPrompt(const std::string& prompt, bool secret) = 0;
};
} // namespace pvm
