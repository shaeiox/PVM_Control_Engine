#pragma once
#include <pvm/core/PromptReader.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <functional>
#include <string>
namespace pvm {
enum class ReadState { Line, Cancelled, End, Interrupted, TooLong };
struct ReadLine {
    ReadState state;
    std::string text;
    int signal = 0;
};
// Only this adapter depends on linenoise. There is one editor per CLI process.
class LineEditor : public PromptReader {
  public:
    using Completer = std::function<CompletionResult(const Words&)>;
    LineEditor();
    ~LineEditor();
    ReadLine read(const std::string& prompt, const Completer& completer);
    std::string readPrompt(const std::string& prompt, bool secret) override;
    void remember(const std::string& line);
    void clearHistory();
    static int pendingSignal();
    static void clearInterrupt();

  private:
    struct Signals;
    Signals* signals_;
};
} // namespace pvm
