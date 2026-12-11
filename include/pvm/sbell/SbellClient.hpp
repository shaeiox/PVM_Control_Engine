#pragma once

#include <string>
#include <vector>
#include <cstddef>
#include <pvm/core/InventorySink.hpp>
#include <pvm/core/PromptReader.hpp>

namespace pvm {

// Drives the external 'sbell' binary with our session token.
class SbellClient {
private:
    std::string token;
    std::size_t queryConcurrency;
    InventorySink* inventory_;
    PromptReader* prompts_;

public:
    static constexpr std::size_t defaultQueryConcurrency = 3;
    explicit SbellClient(const std::string& token,
                         std::size_t concurrency = defaultQueryConcurrency,
                         InventorySink* inventory = nullptr, PromptReader* prompts = nullptr);
    InventorySink* inventory() const { return inventory_; }
    PromptReader* prompts() const { return prompts_; }

    // Read-only user/objects queries only. Each type uses the existing query
    // syntax; no assumptions about support for combined XPath expressions.
    // Results keep input order, regardless of subprocess completion order.
    std::vector<std::string> queryObjects(const std::vector<std::string>& types);

    // Runs `sbell <module> <command> <params> <token>` and returns sbell's
    // raw response.
    //
    // Throws SessionExpired when sbell has no valid session for our token:
    // this is the single classification point for that answer, so commands
    // never sniff for it and just let the exception reach main()'s report.
    // Also throws runtime_error when the 'sbell' binary cannot be started.
    std::string execute(
        const std::string& module,
        const std::string& command,
        const std::string& params = ""
    );

    // True when the response carries <status>success</status>. Commands
    // use it to tell a good answer from an error payload — error payloads
    // are displayed raw so the user sees exactly what sbell said.
    static bool isSuccess(const std::string& output);
};

}
