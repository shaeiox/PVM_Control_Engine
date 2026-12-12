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

    // Brief:
    // Executes `cluster`: fetches VM objects XML, parses the <sball-config> block, and formats the node status.
    //
    // Algorithm:
    // 1. Calls ObjectsQuery::fetch(client) to get the raw VM XML (which includes <sball-config>).
    // 2. Throws BackendFailure if the response is not successful.
    // 3. Calls parseConfig(xml, node) to extract cluster node info.
    // 4. Throws a runtime_error with Error::invalidClusterResponse() when parsing fails.
    // 5. Returns format(node).
    //
    // Parameters:
    // - None (uses the client from BaseCommand).
    //
    // Returns:
    // - A formatted cluster/node status string.
    //
    // Errors:
    // - Throws BackendFailure when the sbell response is not successful.
    // - Throws std::runtime_error when <sball-config> or <node> is missing (Error::invalidClusterResponse()).
    // - May throw SessionExpired from SbellClient::execute (via ObjectsQuery::fetch).
    //
    // Side Effects:
    // - Fetches VM inventory from sbell.
    //
    // Dependencies:
    // - ObjectsQuery::fetch(), SbellClient::isSuccess(), parseConfig(), format(),
    //   BackendFailure, Error::invalidClusterResponse().
    std::string execute() override;

    // Brief:
    // Parses the <sball-config> block from the sbell XML response into a ClusterNode.
    //
    // Algorithm:
    // 1. Logs a "cluster.parse" span.
    // 2. Extracts the <sball-config> element via Xml::sub().
    // 3. Returns false when <sball-config> is missing.
    // 4. Extracts cfgVersion from <version> and twoNodeCluster from <two_nodes_cluster>.
    // 5. Extracts <node> blocks; returns false when none found.
    // 6. Takes the first <node> block.
    // 7. Extracts nodeState and sballState.
    // 8. Extracts release version and date from <release_info> (CDATA-wrapped in real responses).
    // 9. Extracts id, name, domain, ip, port, sballPort from the node.
    // 10. Extracts uptime, load averages, memory, root disk from <resource_usage>.
    // 11. Counts <cpu> elements for cpuCount.
    // 12. Returns true on success.
    //
    // Parameters:
    // - xml: The raw sbell XML response.
    // - out: The ClusterNode to populate.
    //
    // Returns:
    // - true when parsing succeeded, false when the config block is missing or invalid.
    //
    // Errors:
    // - None (returns false on failure instead of throwing).
    //
    // Side Effects:
    // - Logs a "cluster.parse" span.
    //
    // Dependencies:
    // - Xml::sub(), Xml::blocks(), Xml::text(), Convert::toDouble(), Convert::toLongLong(),
    //   LogSpan.
    static bool parseConfig(const std::string& xml, ClusterNode& out);

    // Brief:
    // Formats a ClusterNode into a human-readable string.
    //
    // Algorithm:
    // 1. Logs an "output.format" span.
    // 2. Prints: cluster/node status header, node name and id, node state, s-ball state,
    //    release version and date, config schema and two-node flag, address and ports,
    //    uptime, load average, memory, root disk, CPU count.
    //
    // Parameters:
    // - node: The ClusterNode to format.
    //
    // Returns:
    // - A formatted multi-line status string.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - Logs an "output.format" span.
    //
    // Dependencies:
    // - Format::formatBytes(), LogSpan, std::ostringstream, std::fixed, std::setprecision.
    static std::string format(const ClusterNode& node);
};

}
