#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace pvm {

struct ProcessResult {
    std::string output;
    int exitCode;
    int termSignal = 0;
};

class Process {
public:
    static ProcessResult run(const std::vector<std::string>& args);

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
