#include "EntryController.h"

EntryController::EntryController(IView& display,
                                 IInput& input,
                                 HorizontalSelector& horizontalSelector,
                                 VerticalSelector& verticalSelector,
                                 FieldActionSelector& fieldActionSelector,
                                 ConfirmationSelector& confirmationSelector,
                                 StringPromptSelector& stringPromptSelector,
                                 EntryService& entryService,
                                 CryptoService& cryptoService,
                                 UsbService& usbService,
                                 LedService& ledService,
                                 NvsService& nvsService,
                                 ModelTransformer& modelTransformer)
    : display(display),
      input(input),
      horizontalSelector(horizontalSelector),
      verticalSelector(verticalSelector),
      fieldActionSelector(fieldActionSelector),
      confirmationSelector(confirmationSelector),
      stringPromptSelector(stringPromptSelector),
      entryService(entryService),
      cryptoService(cryptoService),
      usbService(usbService),
      ledService(ledService),
      nvsService(nvsService),
      modelTransformer(modelTransformer) {}

ActionEnum EntryController::actionFieldSelected(Field field) {
    auto action = fieldActionSelector.select(field.getLabel(), field.getValue());

    return action;
}

Entry EntryController::handleEntrySelection(size_t& row) {
    auto entries = entryService.getAllEntries();
    std::reverse(entries.begin(), entries.end()); // last created in first
    auto labels = modelTransformer.toStrings(entries);
    auto selectedIndex = verticalSelector.select(entryService.getVaultName(), labels, true, true);

    row = std::string::npos;
    if (selectedIndex < 0 || static_cast<size_t>(selectedIndex) >= entries.size()) {
        return entryService.getEmptyEntry();
    }
    row = entries.size() - 1 - selectedIndex;
    return entries[selectedIndex];
}

Field EntryController::handleFieldSelection(Entry& selectedEntry) {
    auto fieldValues = modelTransformer.toStrings(selectedEntry);
    std::vector<std::string> fieldLabels = {"User", "Pass", "Note"};
    std::vector<std::string> shortcuts = {"U", "P", "N"};
    // Pass only the masked preview to the menu. The selected field still
    // carries the original value for editing and deliberate USB sends.
    if (globalState.getPasswordMask().hideSaved()) fieldValues[1] = "********";
    auto selectedIndex = verticalSelector.select(selectedEntry.getServiceName(), fieldValues, true, false, fieldLabels, shortcuts, true);

    if (selectedIndex == -1) {
        return Field();
    }

    return Field(fieldLabels[selectedIndex],
                 selectedIndex == 1 ? selectedEntry.getPassword() : fieldValues[selectedIndex],
                 shortcuts[selectedIndex]);
}

bool EntryController::handleEntryCreation() {
    // Check max saved password
    auto entryCount = entryService.getAllEntries().size();
    auto entryLimit = globalState.getMaxSavedPasswordCount();
    if (entryCount >= entryLimit) {
        display.topBar("Passwords Limit", false, false);
        display.subMessage("Can't save more passwords", 2000);
        return false;
    }

    auto servicerName = stringPromptSelector.select("Create a new Entry", "Enter service name", "", true, false, true);
    if (servicerName.empty()) {
        return false;
    }

    // Get the last used username
    auto lastUsername = globalState.getLastUsedUsername();
    if (lastUsername.empty()) {
        auto entries = entryService.getAllEntries();

        if (!entries.empty()) {
            lastUsername = entries.back().getUsername();
        }
    }

    auto randomPassword = cryptoService.generateRandomString(20);
    auto username = stringPromptSelector.select("Username or Email", "Enter username", lastUsername, false, true, false, 3, true);
    if (globalState.getVaultIsLocked()) return false;
    display.subMessage("Loading...", 300); // avoid rendering too fast after OK input
    auto password = stringPromptSelector.accountPassword("Account Password", randomPassword, true);
    if (globalState.getVaultIsLocked()) return false;
    auto notes = stringPromptSelector.select("Notes (Optional)", "Enter notes (OK to pass)", "", false, true, false, 0);
    if (globalState.getVaultIsLocked()) return false;
    notes = notes.empty() ? "No notes" : notes;

    auto entry = Entry(servicerName, username, password, notes);
    entryService.addEntry(entry);
    globalState.setLastUsedUsername(username);
    display.subMessage("Saving...", 0);
    return true;
}

bool EntryController::handleEntryUpdate(size_t row, Entry& entry, Field& field) {
    auto value = field.getLabel() == "Pass"
        ? stringPromptSelector.accountPassword(field.getLabel(), field.getValue())
        : stringPromptSelector.select(field.getLabel(), "Modify the value", field.getValue(), false, true);
    if (globalState.getVaultIsLocked()) return false;
    if (value == field.getValue()) {
        return false;
    }

    Field edited = field;
    edited.setValue(value);
    if (!entryService.updateField(row, entry, edited)) {
        display.subMessage("Entry changed", 1800);
        return false;
    }
    field = edited;
    display.subMessage("Saving...", 0);
    if (field.getLabel() == "User") {
        globalState.setLastUsedUsername(field.getValue());
    }

    return true;
}

bool EntryController::handleEntryDeletion() {
    bool entryUpdated = false;

    while (true) {
        auto entries = entryService.getAllEntries();
        if (entries.empty()) break;
        std::reverse(entries.begin(), entries.end()); // last created in first
        auto labels = modelTransformer.toStrings(entries);
        std::vector<std::string> delLabels(labels.size(), "Del");
        auto selectedIndex = verticalSelector.select("Select to remove", labels, true, true, delLabels);
        if (selectedIndex == -1) {break;}
        delay(200); // debounce in case of double input
        auto confirmation = confirmationSelector.select("Erase Password", "Delete " + labels[selectedIndex] + " ?");
        if (globalState.getVaultIsLocked()) break;
        // The display is newest-first. Delete only the confirmed row, even
        // when multiple records share both the service and username.
        if (confirmation && entryService.deleteEntryAt(entries.size() - 1 - selectedIndex)) {
            entryUpdated = true;
        }
    }

    if (entryUpdated) {
        display.subMessage("Saving...", 0);
    }
    
    return entryUpdated;
}
