#pragma once

#include <pvm/cli/BaseCommand.hpp>

#include <string>

namespace pvm {

// First node of <sball-config>, flattened for display. sbell attaches this
// block to every `user objects` response, so `cluster` costs no extra call.
struct ClusterNode {
    std::string cfgVersion;      // <sball-config><version> (config schema)
    std::string twoNodeCluster;

    std::string nodeState;       // up / ...
    std::string sballState;      // quorate / ...
    std::string version;         // release_info <version> (e.g. 7.2.22)
    std::string date;

    std::string id;
    std::string name;
    std::string domain;
    std::string ip;
    std::string port;
    std::string sballPort;

    std::string uptime;          // seconds
    double load1 = 0;
    double load5 = 0;
    double load15 = 0;
    long long totalMemory = 0;
    long long freeMemory = 0;
    long long rootTotal = 0;
    long long rootFree = 0;
    int cpuCount = 0;
};

// `cluster` — node/cluster view from the <sball-config> block.
class ClusterCommand : public BaseCommand {
public:
    using BaseCommand::BaseCommand;

    std::string execute() override;

    // Pure helpers (static so tests can drive them without sbell).
    static bool parseConfig(const std::string& xml, ClusterNode& out);
    static std::string format(const ClusterNode& node);
};

}
