#include <pvm/core/Error.hpp>
#include <pvm/core/IdentifierResolver.hpp>
#include <pvm/cli/CommandCatalog.hpp>
#include <pvm/shell/InputParser.hpp>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace pvm;
namespace {
void check(bool condition, const char* name) {
    if (!condition)
        throw std::runtime_error(name);
}
struct Capture {
    std::ostream& stream;
    std::streambuf* old;
    Capture(std::ostream& s, std::ostringstream& sink) : stream(s), old(s.rdbuf(sink.rdbuf())) {}
    ~Capture() {
        stream.rdbuf(old);
    }
};
} // namespace
int main() {
    try {
        std::ostringstream output, diagnostics;
        {
            Capture capture(std::cerr, diagnostics);
            // Creating messages/exceptions is silent; presentation is explicit.
            auto expired = SessionExpired();
            check(std::string(expired.what()) == Error::sessionExpired(), "typed auth text");
            check(std::string(TokenUnavailable().what()) == Error::notLoggedIn(), "missing token");
            auto interrupted = ProcessInterrupted(15);
            check(interrupted.signalNumber == 15, "signal semantics unchanged");
            check(std::string(interrupted.what()) == Error::processInterrupted(), "signal text");
            check(std::string(ActionCancelled().what()) == "Action aborted.", "cancellation text");
            check(std::string(BackendFailure("remote detail").what()) == "remote detail",
                  "backend diagnostic remains external data");
            check(diagnostics.str().empty(), "message construction has no side effects");
            Error::showException(ActionCancelled());
            Error::show(Error::authenticationRequired());
        }
        check(diagnostics.str() == "Error: Action aborted.\nAuthentication required.\n",
              "central exception and plain display");
        Error::show(Error::tokenOpenFailed("/test/token"), output);
        check(output.str() == "Failed to open token file: /test/token\n", "parameterized display");
        output.str("");
        {
            Capture capture(std::cout, output);
            Error::showOnTerminal("first\nsecond");
        }
        check(output.str() == "first\r\nsecond\r\n", "raw terminal line endings");
        check(Error::commandUsage("vm stop", "<id>") == "Usage: vm stop <id>", "catalog usage");
        check(Error::powerUsage("vdi", "stop") == "Usage: pce vdi stop <number|uuid|name> [--yes]",
              "power usage");
        check(Error::processExitFailed(7) == "sbell process failed (exit 7)", "exit code text");
        check(Error::unknownInput(true, Error::Subject::Command, {"start", "status"}) ==
                  "Ambiguous command. Candidates: start status. Nothing executed; use the full "
                  "command or Tab.",
              "suggestion formatting");
        check(Error::unknownInput(false, Error::Subject::Option, {}) ==
                  "Unknown option. Nothing executed; use the full command or Tab.",
              "unknown option");
        std::vector<Identifiable> items{{1, "Duplicate", "uuid-one"}, {2, "duplicate", "uuid-two"}};
        const auto message = Error::ambiguousIdentifier("DUPLICATE", items, {0, 1}, "VM");
        check(message == "Ambiguous identifier 'DUPLICATE' matches 2 VMs:\n"
                         "  #1  Duplicate  (uuid-one)\n  #2  duplicate  (uuid-two)\n"
                         "Use the row number or the full UUID.",
              "identifier candidates");
        try {
            IdentifierResolver::resolve(items, "DUPLICATE", "VM", "vms",
                                        Error::noVirtualMachines());
            check(false, "expected ambiguity");
        } catch (const std::runtime_error& e) {
            check(e.what() == message, "resolver uses central formatter");
        }
        check(InputParser::parse("vms;quit").error == Error::shellOperatorsUnsupported(),
              "parser producer");
        check(CommandCatalog::validate({"vm", "info"}, true) ==
                  Error::commandUsage("vm info", "<number|uuid|name>"),
              "catalog producer");
        std::cout << "Error catalog and presentation tests passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
