#include <pvm/logging/Logger.hpp>
#include <pvm/sbell/SbellClient.hpp>

#include <pvm/core/Error.hpp>
#include <pvm/sbell/Constants.hpp>
#include <pvm/sbell/Process.hpp>

#include <stdexcept>
#include <memory>
#include <pvm/core/Xml.hpp>
#include <string>

using namespace std;

namespace pvm {

namespace {

// sbell answers this way when it has no valid session for our token.
bool isUnauthorized(const string& output) {
    return output.find("<what>UnAuthorized</what>") != string::npos
        || output.find("<errno>39</errno>") != string::npos;
}

}

SbellClient::SbellClient(const string& token, size_t concurrency, InventorySink* inventory, PromptReader* prompts)
    : token(token), queryConcurrency(concurrency), inventory_(inventory), prompts_(prompts) {
    if (this->token.empty()) throw runtime_error("Token is empty");
    if (concurrency < 1 || concurrency > 6)
        throw runtime_error("Query concurrency must be between 1 and 6");
}

namespace {
void classify(const ProcessResult& result, LogSpan& request, const LogFields& context = {}) {
    auto finish = [&](const string& outcome, LogFields fields) {
        fields.insert(fields.end(), context.begin(), context.end());
        request.finish(outcome, std::move(fields));
    };
    if (isUnauthorized(result.output)) {
        finish("failed", {{"error_type", "unauthorized"}});
        throw SessionExpired();
    }
    if (result.exitCode != 0) {
        finish("failed", {{"process_exit_code", result.exitCode}, {"error_type", "process_failure"}});
        throw BackendFailure("sbell process failed (exit " + to_string(result.exitCode) + ")");
    }
    if (result.output.empty()) {
        finish("failed", {{"error_type", "empty_response"}});
        throw BackendFailure("Empty sbell response");
    }
    finish(SbellClient::isSuccess(result.output) ? "success" : "failed",
        {{"response_bytes", result.output.size()}, {"response_success", SbellClient::isSuccess(result.output)}});
}
}

string SbellClient::execute(const string& module, const string& command, const string& params) {
    LogSpan request("sbell.request", LogLevel::Info, {{"module", module}, {"operation", command}});
    ProcessResult result = Process::run({sbell::kBinary, module, command, params, token});
    classify(result, request);
    return std::move(result.output);
}

vector<string> SbellClient::queryObjects(const vector<string>& types) {
    LogSpan batch("inventory.query_batch", LogLevel::Info,
        {{"query_count", types.size()}, {"concurrency_limit", queryConcurrency}});
    vector<vector<string>> commands;
    for (const auto& type : types) {
        string params = "<params><query>/objects/object/*[type[text()='"
            + Xml::escape(type) + "']]</query></params>";
        commands.push_back({sbell::kBinary, sbell::kModuleUser, sbell::kCmdObjects, params, token});
    }
    struct QuerySpans {
        unique_ptr<LogSpan> fetch;
        unique_ptr<LogSpan> request;
    };
    vector<QuerySpans> spans(types.size());
    size_t responseFailures = 0;
    try {
        auto results = Process::runBatch(commands, queryConcurrency,
            [&](size_t i) {
                // Explicit parents: requests overlap and may finish out of order.
                // Queue wait is excluded; each span starts when its slot opens.
                LogFields labels{{"family_type", types[i]}, {"query_index", i}};
                spans[i].fetch = make_unique<LogSpan>("inventory.fetch", LogLevel::Debug,
                    labels, batch.contextId());
                labels.emplace_back("module", sbell::kModuleUser);
                labels.emplace_back("operation", sbell::kCmdObjects);
                spans[i].request = make_unique<LogSpan>("sbell.request", LogLevel::Info,
                    labels, spans[i].fetch->contextId());
                return spans[i].request->contextId();
            },
            [&](size_t i, const ProcessResult& result) {
                try { classify(result, *spans[i].request, {{"family_type", types[i]}, {"query_index", i}}); }
                catch (...) { spans[i].fetch->finish("failed"); throw; }
                bool ok = isSuccess(result.output);
                if (!ok) ++responseFailures;
                spans[i].fetch->finish(ok ? "success" : "failed", {{"family_type", types[i]}});
            });
        vector<string> responses;
        for (auto& result : results) responses.push_back(std::move(result.output));
        batch.finish(responseFailures ? "partial_failure" : "success",
            {{"response_failures", responseFailures}, {"query_count", types.size()}, {"concurrency_limit", queryConcurrency}});
        return responses;
    } catch (...) {
        // Process::runBatch has already killed/reaped unfinished children.
        for (auto& query : spans) {
            if (query.request) query.request->finish("cancelled", {{"reason", "batch_aborted"}});
            if (query.fetch) query.fetch->finish("cancelled", {{"reason", "batch_aborted"}});
        }
        throw;
    }
}

bool SbellClient::isSuccess(const string& output) {
    return output.find("<status>success</status>") != string::npos;
}

}
