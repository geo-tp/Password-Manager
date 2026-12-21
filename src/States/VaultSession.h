#pragma once

#include <Models/Entry.h>
#include <Models/Field.h>
#include <Services/CategoryService.h>
#include <Services/EntryService.h>
#include <States/GlobalState.h>

// Everything scoped to a single open vault must be detached together.
// This clears application state. It does not guarantee physical RAM erasure.
class VaultSession {
public:
    VaultSession(EntryService& entries, CategoryService& categories)
        : entries(entries), categories(categories) {}

    size_t selectedIndex = std::string::npos;
    Entry selectedEntry;
    Field selectedField;

    bool reset() {
        auto& state = GlobalState::getInstance();
        const bool wasOpen = !state.getLoadedVaultPath().empty();
        state.setLoadedVaultPath("");
        state.setLoadedVaultPassword("");
        state.setLastUsedUsername("");
        selectedIndex = std::string::npos;
        selectedEntry = Entry{};
        selectedField = Field{};
        std::vector<Entry> emptyEntries;
        std::vector<Category> emptyCategories;
        std::string emptyName;
        entries.setEntries(emptyEntries);
        entries.setContainerName(emptyName);
        categories.setCategories(emptyCategories);
        return wasOpen;
    }

private:
    EntryService& entries;
    CategoryService& categories;
};
