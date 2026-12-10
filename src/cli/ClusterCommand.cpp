#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/ClusterCommand.hpp>

#include <pvm/sbell/ObjectsQuery.hpp>

#include <pvm/core/Convert.hpp>
#include <pvm/core/Format.hpp>
#include <pvm/core/Xml.hpp>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

string ClusterCommand::execute() {
    string xml = ObjectsQuery::fetch(client);

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!SbellClient::isSuccess(xml)) {
        throw BackendFailure(xml);
    }

    ClusterNode node;

    if (!parseConfig(xml, node)) {
        throw runtime_error(
            "Invalid sbell response: <sball-config> not found"
        );
    }

    return format(node);
}

bool ClusterCommand::parseConfig(const string& xml, ClusterNode& out) {
    LogSpan parse("cluster.parse", LogLevel::Debug, {{"response_bytes", xml.size()}});
    const string cfg = Xml::sub(xml, "sball-config");

    if (cfg.empty()) {
        parse.finish("failed");
        return false;
    }

    // Config schema version (not the release version — that lives in
    // release_info further down).
    out.cfgVersion = Xml::text(cfg, "version");
    out.twoNodeCluster = Xml::text(cfg, "two_nodes_cluster");

    vector<string> nodes = Xml::blocks(cfg, "<node>", "</node>");

    if (nodes.empty()) {
        parse.finish("failed");
        return false;
    }

    const string& node = nodes[0];

    out.nodeState = Xml::text(node, "node-state");
    out.sballState = Xml::text(node, "sball-state");

    // Release version/date — CDATA-wrapped in real responses.
    const string release = Xml::sub(node, "release_info");

    out.version = Xml::text(release, "version");
    out.date = Xml::text(release, "date");

    out.id = Xml::text(node, "id");
    out.name = Xml::text(node, "name");
    out.domain = Xml::text(node, "domain");
    out.ip = Xml::text(node, "ip");
    out.port = Xml::text(node, "port");
    out.sballPort = Xml::text(node, "sball_port");

    const string usage = Xml::sub(node, "resource_usage");

    out.uptime = Xml::text(usage, "uptime");
    out.load1 = Convert::toDouble(Xml::text(usage, "load_average_1m"));
    out.load5 = Convert::toDouble(Xml::text(usage, "load_average_5m"));
    out.load15 = Convert::toDouble(Xml::text(usage, "load_average_15m"));

    out.totalMemory = Convert::toLongLong(
        Xml::text(usage, "total_memory")
    );
    out.freeMemory = Convert::toLongLong(
        Xml::text(usage, "free_memory")
    );

    // One <cpu> element per core.
    out.cpuCount = (int) Xml::blocks(
        usage,
        "<cpu>",
        "</cpu>"
    ).size();

    const string root = Xml::sub(usage, "root");

    out.rootTotal = Convert::toLongLong(Xml::text(root, "total"));
    out.rootFree = Convert::toLongLong(Xml::text(root, "free"));

    return true;
}

string ClusterCommand::format(const ClusterNode& node) {
    LogSpan formatting("output.format", LogLevel::Debug);
    ostringstream out;

    out << "Cluster / node status\n";

    out << "  Node          : " << node.name;

    if (!node.id.empty()) {
        out << " (id " << node.id << ")";
    }

    out << "\n";

    out << "  Node state    : " << node.nodeState << "\n";
    out << "  S-ball state  : " << node.sballState << "\n";

    out << "  Release       : " << node.version;

    if (!node.date.empty()) {
        out << " (" << node.date << ")";
    }

    out << "\n";

    out << "  Config        : schema " << node.cfgVersion
        << ", two-node cluster: " << node.twoNodeCluster
        << "\n";

    out << "  Address       : " << node.ip;

    if (!node.port.empty()) {
        out << "   port " << node.port;
    }

    if (!node.sballPort.empty()) {
        out << "   sball port " << node.sballPort;
    }

    if (!node.domain.empty()) {
        out << "   domain " << node.domain;
    }

    out << "\n";

    out << "  Uptime        : " << node.uptime << " s\n";

    ostringstream load;
    load.precision(2);

    load << fixed
         << node.load1 << " / "
         << node.load5 << " / "
         << node.load15;

    out << "  Load average  : " << load.str() << "\n";

    out << "  Memory        : "
        << Format::formatBytes(node.totalMemory) << " total, "
        << Format::formatBytes(node.freeMemory) << " free"
        << "\n";

    out << "  Root disk (/) : "
        << Format::formatBytes(node.rootTotal) << " total, "
        << Format::formatBytes(node.rootFree) << " free"
        << "\n";

    out << "  CPUs          : " << node.cpuCount << "\n";

    return out.str();
}

}
