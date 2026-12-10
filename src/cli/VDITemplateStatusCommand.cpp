#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>
#include <pvm/cli/VDITemplateStatusCommand.hpp>

#include <pvm/core/IdentifierResolver.hpp>
#include <pvm/cli/VDIStatusCommand.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <string>
#include <vector>

using namespace std;

namespace pvm {

VDITemplateStatusCommand::VDITemplateStatusCommand(
    SbellClient& client,
    const string& id
)
    : BaseCommand(client),
      id(id) {

}

string VDITemplateStatusCommand::execute() {
    VdiQuery::DesktopList list = VdiQuery::fetchTemplates(client);

    // Preserve the backend diagnostic, but propagate failure to the CLI exit status.
    if (!list.failureRaw.empty()) {
        throw BackendFailure(list.failureRaw);
    }

    vector<Identifiable> items;

    for (const DesktopRecord& d : list.records) {
        items.push_back({d.index, d.name, d.uuid});
    }

    // Throws with a helpful message when the identifier does not resolve.
    int index = IdentifierResolver::resolve(
        items,
        id,
        "Template",
        "vdi template",
        "No desktop templates found."
    );

    // The detail view is shared with `vdi status`; the formatter skips
    // the ownership lines for templates by type.
    return VDIStatusCommand::formatDetail(list.records[index], "");
}

}
