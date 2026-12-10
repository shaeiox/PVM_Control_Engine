#include <pvm/services/PowerArgs.hpp>

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace pvm {

PowerArgs PowerArgsParser::parse(
    const vector<string>& args,
    size_t first,
    const string& usage,
    const string& missingIdUsage
) {
    PowerArgs parsed;

    for (size_t i = first; i < args.size(); ++i) {
        const string& arg = args[i];

        if (arg == "--yes" || arg == "-y") {
            parsed.assumeYes = true;
        }
        else if (arg.size() > 1 && arg[0] == '-') {
            // Unknown flag.
            throw runtime_error(usage);
        }
        else if (parsed.id.empty()) {
            parsed.id = arg;
        }
        else {
            // More than one identifier.
            throw runtime_error(usage);
        }
    }

    if (parsed.id.empty()) {
        throw runtime_error(missingIdUsage);
    }

    return parsed;
}

}
