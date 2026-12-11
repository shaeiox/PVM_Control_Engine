#include <pvm/core/Error.hpp>
#include <pvm/logging/Logger.hpp>
#include <pvm/services/ActionTarget.hpp>

#include <pvm/sbell/ObjectsQuery.hpp>
#include <pvm/sbell/VdiQuery.hpp>

#include <string>
#include <vector>

using namespace std;

namespace pvm {

namespace {

PowerTarget makeTarget(const PowerFamily& family, int index) {
    const Identifiable& item = family.items[index];

    return PowerTarget{
        family.noun,
        item.number,
        item.name,
        item.uuid
    };
}

PowerFamily vmFamilyFromXml(const string& xml, InventorySink* inventory) {
    PowerFamily family;

    family.noun = "VM";
    family.listCommand = "vms";
    family.emptyMessage = Error::noVirtualMachines();

    for (const VmRecord& vm : ObjectsQuery::parseVms(xml, inventory)) {
        family.items.push_back({vm.index, vm.name, vm.uuid});
    }

    return family;
}

PowerFamily desktopFamilyFromRecords(const vector<DesktopRecord>& records) {
    PowerFamily family;

    family.noun = "Desktop";
    family.listCommand = "vdis";
    family.emptyMessage = Error::noVirtualDesktops();

    for (const DesktopRecord& d : records) {
        family.items.push_back({d.index, d.name, d.uuid});
    }

    return family;
}

PowerFamily templateFamilyFromRecords(const vector<DesktopRecord>& records) {
    PowerFamily family;

    family.noun = "Template";
    family.listCommand = "vdi template";
    family.emptyMessage = Error::noDesktopTemplates();

    for (const DesktopRecord& d : records) {
        family.items.push_back({d.index, d.name, d.uuid});
    }

    return family;
}

}

bool ActionTargetResolver::usesGlobalSearch(const string& id) {
    return !IdentifierResolver::isRowNumber(id)
        && IdentifierResolver::looksLikeUuid(id);
}

ActionTargetResolver::FamilyFetch ActionTargetResolver::fetchOtherFamilies(
    SbellClient& client,
    const string& excludeNoun
) {
    LogSpan fetch("target.fetch_other_families", LogLevel::Debug);
    FamilyFetch result;

    if (excludeNoun != "VM") {
        string xml = ObjectsQuery::fetch(client);

        if (!SbellClient::isSuccess(xml)) {
            fetch.finish("failed");
            result.failureRaw = xml;

            return result;
        }

        result.families.push_back(vmFamilyFromXml(xml, client.inventory()));
    }

    if (excludeNoun != "Desktop") {
        VdiQuery::DesktopList list = VdiQuery::fetchAllDesktops(client);

        if (!list.failureRaw.empty()) {
            fetch.finish("failed");
            result.failureRaw = list.failureRaw;

            return result;
        }

        result.families.push_back(desktopFamilyFromRecords(list.records));
    }

    if (excludeNoun != "Template") {
        // Best effort: a failed template query must not block the
        // action, it just leaves templates out of the global search.
        VdiQuery::DesktopList list = VdiQuery::fetchTemplates(client);

        if (list.failureRaw.empty()) {
            result.families.push_back(
                templateFamilyFromRecords(list.records)
            );
        } else {
            Logger::instance().event(LogLevel::Warn, "inventory.template_search_skipped");
        }
    }

    return result;
}

PowerTarget ActionTargetResolver::resolve(
    const PowerFamily& own,
    const vector<PowerFamily>& others,
    const string& id
) {
    LogSpan resolveSpan("target.resolve", LogLevel::Debug);
    if (usesGlobalSearch(id)) {
        // Own family first, then the others — uuids are unique across
        // families, so the first unique hit is the target.
        int index = IdentifierResolver::matchUuid(own.items, id, own.noun);

        if (index >= 0) {
            return makeTarget(own, index);
        }

        for (const PowerFamily& other : others) {
            index = IdentifierResolver::matchUuid(other.items, id, other.noun);

            if (index >= 0) {
                return makeTarget(other, index);
            }
        }

        // No uuid matched anywhere: fall through to the scoped resolve()
        // so names that happen to look like uuids still work and the
        // error message stays family-specific.
    }

    int index = IdentifierResolver::resolve(
        own.items,
        id,
        own.noun,
        own.listCommand,
        own.emptyMessage
    );

    return makeTarget(own, index);
}

}
