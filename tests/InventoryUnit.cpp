#include <algorithm>
#include <iostream>
#include <pvm/core/Error.hpp>
#include <pvm/sbell/ObjectsQuery.hpp>
#include <pvm/sbell/VdiQuery.hpp>
#include <pvm/shell/CompletionCache.hpp>
#include <stdexcept>
using namespace pvm;
namespace {
void check(bool value, const char *label) {
    if (!value)
        throw std::runtime_error(label);
}
const std::string id = "11111111-1111-1111-1111-111111111111";
std::string envelope(const std::string &body) {
    return "<response><status>success</status>" + body + "</response>";
}
std::string record(const std::string &tag, const std::string &fields = {}) {
    return "<" + tag + "><uuid>" + id + "</uuid><name><![CDATA[Test <VM>]]></name>" + fields +
           "</" + tag + ">";
}
template <class F> void rejects(F function) {
    try {
        function();
    } catch (const InventoryParseError &) {
        return;
    }
    throw std::runtime_error("malformed inventory was not rejected");
}
} // namespace
int main() {
    try {
        CompletionCache cache;
        auto valid = envelope(record("pvm_vmm_obj",
                                     "<hardware><memory><size>bad</size></memory></hardware>"
                                     "<owner><uuid>nested</uuid><name>not the VM</name></owner>"));
        auto vms = ObjectsQuery::parseVms(valid, &cache);
        check(vms.size() == 1 && vms[0].uuid == id && vms[0].name == "Test <VM>",
              "identity scope and CDATA");
        check(vms[0].memoryMb == 0 && vms[0].core == 0, "optional numbers remain tolerant");
        check(ObjectsQuery::parseVms(valid + "STDERR_DIAGNOSTIC").size() == 1,
              "merged stderr suffix");
        check(ObjectsQuery::parseVms("<?xml version=\"1.0\"?>" + valid).size() == 1,
              "XML declaration");
        check(ObjectsQuery::parseVms(envelope("<!--<pvm_vmm_obj>fake</pvm_vmm_obj>-->")).empty(),
              "comment is not object");
        const std::vector<std::string> malformed = {
            "",
            "not XML",
            "<response><status>success</status>",
            "<response><status>success</status><pvm_vmm_obj></response>",
            envelope("<pvm_vmm_obj>"),
            envelope("</pvm_vmm_obj>"),
            envelope("<pvm_vmm_obj><uuid>not-a-uuid</uuid><name>bad</name></pvm_vmm_obj>"),
            envelope("<pvm_vmm_obj><uuid>" + id +
                     "</uuid><name><![CDATA[  ]]></name></pvm_vmm_obj>"),
            envelope("<pvm_vmm_obj/>"),
            envelope("<pvm_vmm_obj><name>Missing UUID</name></pvm_vmm_obj>"),
            envelope("<pvm_vmm_obj><uuid>" + id + "</uuid></pvm_vmm_obj>"),
            envelope(record("pvm_vmm_obj", "<name>duplicate</name>")),
            envelope(record("pvm_vmm_obj", "<uuid>" + id + "</uuid>")),
            envelope(record("pvm_vmm_obj", "<owner></wrong>")),
            envelope(record("pvm_vmm_obj", record("pvm_vmm_obj"))),
            envelope(record("pvm_vmm_obj") + "<pvm_vmm_obj>"),
            envelope(record("pvm_desktop_obj")),
            envelope("<pvm_future_obj/>"),
            "<response/>",
            "<response><status>unknown</status></response>",
            envelope("<status>success</status>"),
            valid + "<broken",
            valid + valid,
            "<!DOCTYPE response>" + valid,
            envelope(record("pvm_vmm_obj", "<![CDATA[unclosed"))};
        for (const auto &xml : malformed) {
            rejects([&] { ObjectsQuery::parseVms(xml, &cache); });
            check(cache.get(InventoryKind::Vm).items.size() == 1,
                  "bad response cannot replace cache");
        }
        check(ObjectsQuery::parseVms(envelope(""), &cache).empty(), "valid empty response");
        check(cache.get(InventoryKind::Vm).loaded && cache.get(InventoryKind::Vm).items.empty(),
              "valid empty publishes");
        check(ObjectsQuery::parseVms("<status>success</status>").empty(),
              "bare status compatibility");
        std::string deep;
        for (int i = 0; i < 130; ++i)
            deep += "<nested>";
        for (int i = 0; i < 130; ++i)
            deep += "</nested>";
        rejects([&] { ObjectsQuery::parseVms(envelope(deep)); });
        const auto desktop = envelope(record("pvm_desktop_obj"));
        check(VdiQuery::parseDesktops(desktop, VdiQuery::templateType()).size() == 1,
              "template uses desktop schema");
        rejects([&] { VdiQuery::parseDesktops(valid, "desktop"); });
        rejects([&] { VdiQuery::parseDesktops(envelope("<pvm_desktop_obj>"), "desktop"); });
        const std::string error =
            "<status>error</status><description>unsupported family</description>";
        auto families = VdiQuery::desktopFamilies();
        check(families.size() == VdiQuery::desktopTypes().size(), "query/policy size");
        for (size_t i = 0; i < families.size(); ++i)
            check(families[i].type == VdiQuery::desktopTypes()[i], "query/policy ordering");
        check(std::count_if(families.begin(), families.end(),
                            [](const auto &f) { return f.required; }) == 1,
              "one required family");
        // Moving the required family must not change the failure policy.
        std::rotate(families.begin(), families.begin() + 1, families.end());
        std::vector<std::string> responses(families.size(), desktop);
        for (size_t i = 0; i < families.size(); ++i)
            responses[i] =
                envelope(record("pvm_desktop_obj", "<type>" + families[i].type + "</type>"));
        responses[0] = error;
        auto partial = VdiQuery::parseDesktopResponses(families, responses);
        check(partial.failureRaw.empty() && !partial.complete &&
                  partial.records.size() == families.size() - 1,
              "first optional family remains optional");
        for (size_t i = 0; i < partial.records.size(); ++i)
            check(partial.records[i].index == static_cast<int>(i + 1) &&
                      partial.records[i].type == families[i + 1].type,
                  "stable renumbering");
        responses.back() = error;
        auto failed = VdiQuery::parseDesktopResponses(families, responses);
        check(!failed.failureRaw.empty() && !failed.complete && failed.records.empty(),
              "last required remains required");
        responses.assign(families.size(), envelope(""));
        auto empty = VdiQuery::parseDesktopResponses(families, responses);
        check(empty.complete && empty.records.empty() && empty.failureRaw.empty(),
              "all families valid empty");
        responses[0] = envelope("<pvm_desktop_obj>");
        rejects([&] { VdiQuery::parseDesktopResponses(families, responses); });
        rejects([&] { VdiQuery::parseDesktopResponses(families, {}); });
        std::cout << "Inventory boundaries and family policy passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
