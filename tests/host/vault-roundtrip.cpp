// No device, disk files or external inputs. Compile with the production
// vault controller, serializer and CryptoService, using host Mbed TLS.
#include <cassert>
#include <iostream>
#include <map>
#include <Controllers/VaultController.h>
#include <States/VaultSession.h>
#include <Views/MockView.h>

using Bytes = std::vector<uint8_t>;
static std::map<std::string, Bytes> card;
static bool available = true, full = false;
SdService::SdService() = default;
bool SdService::begin() { return sdCardMounted = available; }
void SdService::close() { sdCardMounted = false; }
bool SdService::isFile(const std::string& path) { return card.count(path); }
bool SdService::isDirectory(const std::string& path) { return path == "/vaults"; }
bool SdService::ensureDirectory(const std::string& path) { return isDirectory(path); }
std::string SdService::getFileName(const std::string& path) { return path.substr(8, path.size()-14); }
std::string SdService::getParentDirectory(const std::string& path) {
    return path == "/vaults" ? "/" : "/vaults";
}
std::vector<std::string> SdService::getCachedDirectoryElements(const std::string& path) {
    if (path == "/") return {"vaults"};
    std::vector<std::string> names;
    for (const auto& file : card) names.push_back(file.first.substr(8));
    return names;
}
Bytes SdService::readBinaryFile(const std::string& path) {
    assert(sdCardMounted);
    return isFile(path) ? card.at(path) : Bytes{};
}
bool SdService::validateVaultFile(const std::string& path) { return isFile(path); }
vault_storage::Result SdService::saveVault(const std::string& path, const Bytes& data, bool replace) {
    assert(sdCardMounted);
    if (full || replace!=isFile(path)) return vault_storage::Result::Failed;
    card[path] = data;
    return vault_storage::Result::Saved;
}
struct Keys : IInput {
    std::string keys;
    char handler() override {
        assert(!keys.empty());
        auto key = keys.front();
        keys.erase(0,1);
        return key;
    }
    void waitPress() override { std::abort(); }
};

int main() {
    MockView view;
    Keys keys;
    InactivityManager idle(view);
    HorizontalSelector horizontal(view,keys,idle);
    VerticalSelector vertical(view,keys,idle);
    ConfirmationSelector confirm(view,keys);
    StringPromptSelector prompt(view,keys);
    SdService sd;
    NvsService nvs;
    EntryRepository entriesRepo;
    EntryService entries(entriesRepo);
    CategoryRepository groupsRepo;
    CategoryService groups(groupsRepo);
    CryptoService crypto;
    JsonTransformer json;
    ModelTransformer models;
    VaultController controller(view,keys,horizontal,vertical,confirm,prompt,sd,nvs,
                               groups,entries,crypto,json,models);
    VaultSession session(entries,groups);
    const auto suggestion = crypto.generateRandomString(20);
    keys.keys = "\n";
    assert(prompt.accountPassword("Create",suggestion,true)==suggestion);
    assert(view.editorFrames.size()==1 && view.editorFrames.front()==suggestion);
    view.editorFrames.clear();
    const std::string master = "Fixture-only-29%";
    const std::string sample = "BbZzCcMm%5@#\"?";
    for (const std::string name : {"Alpha", "Bravo"}) {
        keys.keys = name+"\n"+master+"\n"+master+"\n";
        assert(controller.handleVaultCreation() && keys.keys.empty());
        assert(entries.getAllEntries().empty());
        if (name=="Alpha") {
            entries.addEntry(Entry("local","tester",sample,"unchanged"));
            entries.addEntry(Entry("local","tester",sample,"unchanged"));
            groups.addCategory(Category(1,"test"));
            assert(controller.handleVaultSave());
        }
        assert(session.reset());
    }
    assert(card.size()==2);
    const auto original = card;
    keys.keys = "\n\nunrelated-dummy\n,,";
    assert(!controller.handleVaultLoading() && keys.keys.empty());
    assert(!session.reset() && entries.getAllEntries().empty() && card==original);

    const auto open = [&](bool second) {
        view.editorFrames.clear();
        keys.keys = std::string(second ? "\n.\n" : "\n\n")+master+"\n";
        assert(controller.handleVaultLoading() && keys.keys.empty());
        assert(!view.editorFrames.empty());
        for (const auto& frame : view.editorFrames) assert(frame.find_first_not_of('*')==std::string::npos);
    };
    open(false);
    assert(entries.getAllEntries().size()==2 && groups.getAllCategories().size()==1);
    auto item = entries.getAllEntries().at(1);
    assert(item.getPassword()==sample);
    assert(entries.updateField(1,item,Field("Note","edited")));
    available=false;
    assert(!controller.handleVaultSave() && original==card);
    available=true;
    full=true;
    assert(!controller.handleVaultSave() && original==card);
    full=false;
    assert(session.reset());
    open(false);
    assert(entries.getAllEntries().at(1).getNotes()=="unchanged");
    item = entries.getAllEntries().at(1);
    assert(entries.updateField(1,item,Field("Note","edited")));
    assert(controller.handleVaultSave() && session.reset());
    open(true);
    assert(entries.getAllEntries().empty() && groups.getAllCategories().empty());
    assert(session.reset());
    open(false);
    const auto saved = entries.getAllEntries();
    assert(saved.at(0).getNotes()=="unchanged" && saved.at(1).getNotes()=="edited");
    assert(saved.at(1).getPassword()==sample && session.reset());
    std::cout << "PASS  two disposable vaults, encrypted round trip, rejected incorrect input, "
                 "duplicate edit, unavailable/full storage, session separation and masked reopening\n";
}
