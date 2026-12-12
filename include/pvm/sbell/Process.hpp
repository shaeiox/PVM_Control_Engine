#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace pvm {

// Holds the result of running an external process.
struct ProcessResult {
    std::string output;  // Captured stdout/stderr.
    int exitCode;        // Process exit code.
    int termSignal = 0;  // Signal number if terminated by a signal (0 otherwise).
};

class Process {
public:
    // Brief:
    // Runs a single external process and returns its result.
    //
    // Algorithm:
    // 1. Calls runBatch() with a single command and concurrency 1.
    // 2. Returns the first (and only) result.
    //
    // Parameters:
    // - args: The command-line arguments (argv) for the process.
    //
    // Returns:
    // - A ProcessResult with output, exit code, and termination signal.
    //
    // Errors:
    // - Throws std::runtime_error if the process cannot be started, waited for, etc.
    //
    // Side Effects:
    // - Spawns a child process.
    //
    // Dependencies:
    // - runBatch().
    static ProcessResult run(const std::vector<std::string>& args);

    // Brief:
    // Runs multiple external processes concurrently with bounded concurrency.
    //
    // Algorithm:
    // 1. Validates concurrency is in range 1..6.
    // 2. Validates each command has a non-empty first argument.
    // 3. Installs signal handlers for SIGINT, SIGTERM, SIGHUP.
    // 4. Loops until all commands complete:
    //    a. Spawns new processes while slots are available (up to concurrency).
    //    b. Polls process output pipes with a 10ms timeout.
    //    c. Drains output from ready pipes (bounded reads to prevent starvation).
    //    d. Reaps finished processes and collects results.
    // 5. If interrupted by a signal, kills all active process groups and reaps children.
    // 6. Returns results in input order.
    //
    // Parameters:
    // - commands: A list of command argument vectors.
    // - concurrency: Maximum number of simultaneous processes (1..6).
    // - started: Optional callback invoked when a process starts; returns a span context id.
    // - finished: Optional callback invoked when a process finishes with its result.
    //
    // Returns:
    // - A vector of ProcessResult objects, one per command, in input order.
    //
    // Errors:
    // - Throws std::runtime_error for invalid concurrency, missing command,
    //   pipe creation failure, spawn failure, poll failure, wait failure,
    //   output read failure, or signal interruption.
    //
    // Side Effects:
    // - Spawns child processes.
    // - Installs and removes signal handlers.
    // - Kills process groups on interruption.
    //
    // Dependencies:
    // - posix_spawnp, poll, waitpid, kill, sigaction.
    // Single-threaded posix_spawnp/poll loop. Results retain input order;
    // callbacks run on the parent thread in actual launch/completion order.
    // Callbacks must not log argv (credentials live there). A thrown callback
    // aborts the batch: active process groups are killed and children reaped.
    using Started = std::function<std::uint64_t(std::size_t)>;
    using Finished = std::function<void(std::size_t, const ProcessResult&)>;
    static std::vector<ProcessResult> runBatch(
        const std::vector<std::vector<std::string>>& commands,
        std::size_t concurrency,
        const Started& started = {}, const Finished& finished = {}
    );
};

}
