#pragma once

#include "BaseCommand.hpp"

#include <string>

using namespace std;

// First node of <sball-config>, flattened for display. sbell attaches this
// block to every `user objects` response, so `cluster` costs no extra call.
struct ClusterNode {
    string cfgVersion;      // <sball-config><version> (config schema)
    string twoNodeCluster;

    string nodeState;       // up / ...
    string sballState;      // quorate / ...
    string version;         // release_info <version> (e.g. 7.2.22)
    string date;

    string id;
    string name;
    string domain;
    string ip;
    string port;
    string sballPort;

    string uptime;          // seconds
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

    string execute() override;

    // Pure helpers (static so tests can drive them without sbell).
    static bool parseConfig(const string& xml, ClusterNode& out);
    static string format(const ClusterNode& node);
};
