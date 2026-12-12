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

    // Brief:
    // Constructs an SbellClient with a session token and optional concurrency, inventory sink, and prompt reader.
    //
    // Algorithm:
    // 1. Stores the token, concurrency, inventory, and prompts pointers.
    // 2. Throws if the token is empty.
    // 3. Throws if concurrency is outside the range 1..6.
    //
    // Parameters:
    // - token: The session token obtained from login.
    // - concurrency: Maximum parallel queries (1..6, default 3).
    // - inventory: Optional inventory sink for publishing parsed records.
    // - prompts: Optional prompt reader for interactive confirmation.
    //
    // Returns:
    // - Nothing (constructor).
    //
    // Errors:
    // - Throws std::runtime_error when the token is empty (Error::clientTokenEmpty()).
    // - Throws std::runtime_error when concurrency is not 1..6 (Error::invalidQueryConcurrency()).
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - Error::clientTokenEmpty(), Error::invalidQueryConcurrency().
    explicit SbellClient(const std::string& token,
                         std::size_t concurrency = defaultQueryConcurrency,
                         InventorySink* inventory = nullptr, PromptReader* prompts = nullptr);

    // Brief:
    // Returns the inventory sink pointer.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - The InventorySink pointer (may be nullptr).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    InventorySink* inventory() const { return inventory_; }

    // Brief:
    // Returns the prompt reader pointer.
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - The PromptReader pointer (may be nullptr).
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    PromptReader* prompts() const { return prompts_; }

    // Brief:
    // Runs read-only user/objects queries for multiple types concurrently.
    //
    // Algorithm:
    // 1. For each type, builds an sbell command line: sbell user objects <params> <token>.
    // 2. Runs all commands concurrently via Process::runBatch() with the configured concurrency.
    // 3. Each command classifies its result: unauthorized -> SessionExpired, non-zero exit -> BackendFailure,
    //    empty output -> BackendFailure, otherwise success/failed based on <status>success</status>.
    // 4. Collects raw output strings in input order regardless of completion order.
    // 5. Returns the response strings.
    //
    // Parameters:
    // - types: The list of object type strings to query.
    //
    // Returns:
    // - A vector of raw XML response strings, one per type, in input order.
    //
    // Errors:
    // - Throws SessionExpired when sbell reports UnAuthorized for any query.
    // - Throws BackendFailure for process failures or empty responses.
    // - Throws std::runtime_error for invalid concurrency or missing command.
    //
    // Side Effects:
    // - Spawns concurrent sbell processes.
    // - Installs signal handlers for the batch duration.
    //
    // Dependencies:
    // - Process::runBatch(), SbellClient::isSuccess(), Xml::escape(),
    //   sbell::kBinary, sbell::kModuleUser, sbell::kCmdObjects.
    // Read-only user/objects queries only. Each type uses the existing query
    // syntax; no assumptions about support for combined XPath expressions.
    // Results keep input order, regardless of subprocess completion order.
    std::vector<std::string> queryObjects(const std::vector<std::string>& types);

    // Brief:
    // Runs `sbell <module> <command> <params> <token>` and returns sbell's raw response.
    //
    // Algorithm:
    // 1. Spawns the sbell process with module, command, params, and token as arguments.
    // 2. Classifies the result:
    //    - UnAuthorized marker -> throws SessionExpired.
    //    - Non-zero exit -> throws BackendFailure.
    //    - Empty output -> throws BackendFailure.
    // 3. Returns the raw output string.
    //
    // Parameters:
    // - module: The sbell module name (e.g. "user", "vm").
    // - command: The sbell command name (e.g. "objects", "login").
    // - params: The XML params string (default empty).
    //
    // Returns:
    // - The raw response string from sbell.
    //
    // Errors:
    // - Throws SessionExpired when sbell has no valid session for our token.
    // - Throws std::runtime_error when the sbell binary cannot be started.
    // - Throws BackendFailure for process failures or empty responses.
    //
    // Side Effects:
    // - Spawns the external sbell process.
    //
    // Dependencies:
    // - Process::run(), SbellClient::isSuccess(), Error::processExitFailed(),
    //   Error::emptyBackendResponse(), sbell::kBinary.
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

    // Brief:
    // Checks whether an sbell response carries a success status.
    //
    // Algorithm:
    // 1. Searches for the substring "<status>success</status>" in the output.
    // 2. Returns true if found, false otherwise.
    //
    // Parameters:
    // - output: The raw sbell response string.
    //
    // Returns:
    // - true when the response contains <status>success</status>.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    // True when the response carries <status>success</status>. Commands
    // use it to tell a good answer from an error payload — error payloads
    // are displayed raw so the user sees exactly what sbell said.
    static bool isSuccess(const std::string& output);
};

}
