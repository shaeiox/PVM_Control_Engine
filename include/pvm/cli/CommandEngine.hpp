#pragma once
#include <pvm/logging/LogConfig.hpp>
#include <pvm/sbell/SbellClient.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <functional>
namespace pvm {
// Structured failure information for the interactive frontend; CLI exit codes
// remain unchanged. Never infer authentication state from diagnostic strings.
struct CommandOutcome {
    bool authenticationRequired = false;
    bool cancelled = false;
};
struct ExecutionOptions {
    bool debug = false, noLog = false, shell = false, exactCommand = false;
    std::size_t queryConcurrency = SbellClient::defaultQueryConcurrency;
    std::string sessionId;
    InventorySink* inventory = nullptr;
    PromptReader* prompts = nullptr;
};
// One command transaction. The shell loop owns prompt/history/navigation; this
// function owns validation, logging, authentication and backend dispatch.
bool parseGlobalOptions(Words& args, ExecutionOptions& options);
int executeCommand(Words args, const LogSettings& settings, const ExecutionOptions& defaults = {},
                   const std::function<int()>& local = {}, CommandOutcome* outcome = nullptr);
void recordSessionEvent(const char* event, const LogSettings& settings,
                        const ExecutionOptions& options);
} // namespace pvm
