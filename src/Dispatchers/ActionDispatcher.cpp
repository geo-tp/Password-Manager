#include "ActionDispatcher.h"
#ifdef CARDPUTER_USB_PROBE
#include <Diagnostics/UsbProbe.h>
#endif

ActionDispatcher::ActionDispatcher(DependencyProvider& provider)
    : provider(provider), 
      context(ContextEnum::NoVault),
      session(provider.getEntryService(), provider.getCategoryService()) {}

void ActionDispatcher::setup() {
    provider.getUtilityController().handleLoadNvs();
#ifdef CARDPUTER_USB_PROBE
    UsbProbe::run(provider.getUsbService(), provider.getInput(), provider.getView());
#else
    // Enumerate at startup. Attachment alone never schedules a field for typing.
    provider.getUsbService().begin();
#endif
    provider.getUtilityController().handleWelcome();
}

void ActionDispatcher::run() {
    while (true) {
        auto action = determineActionByContext();
        // A selector may have timed out while the dispatcher was waiting.
        // Discard any pending action before running the next selector.
        if (globalState.getVaultIsLocked()) continue;
        executeAction(action);
    }
}

ActionEnum ActionDispatcher::determineActionByContext() {
    auto action = ActionEnum::None;

    if (globalState.getVaultIsLocked()) {
        context = ContextEnum::NoVault;
        const bool wasOpen = session.reset();
        provider.getUtilityController().handleInactivity(wasOpen);
    }

    switch (context) {
        case ContextEnum::NoVault:
            action = provider.getVaultController().actionNoVault();
            break;

        case ContextEnum::VaultSelected:
            action = provider.getVaultController().actionVaultSelected();
            if (action == ActionEnum::None && !globalState.getVaultIsLocked()) {
                session.reset();
                context = ContextEnum::NoVault;
            }
            break;

        case ContextEnum::VaultLoaded:
            action = ActionEnum::SelectEntry;
            break;

        case ContextEnum::EntrySelected:
            action = ActionEnum::SelectField;
            break;

        case ContextEnum::FieldSelected:
            action = provider.getEntryController().actionFieldSelected(session.selectedField);
            if (action == ActionEnum::None) {context = ContextEnum::EntrySelected;}
            break;
    }

    return action;
}

void ActionDispatcher::executeAction(ActionEnum action) {
    bool confirmation;
    switch (action) {
        case ActionEnum::CreateVault:
            session.reset();
            confirmation = provider.getVaultController().handleVaultCreation();
            if (confirmation) {
                context = ContextEnum::VaultSelected;
            }
            break;

        case ActionEnum::OpenVault:
            session.reset();
            confirmation = provider.getVaultController().handleVaultLoading();
            if (confirmation) {
                context = ContextEnum::VaultSelected;
            }
            break;

        case ActionEnum::SelectEntry:
            session.selectedEntry = provider.getEntryController().handleEntrySelection(session.selectedIndex);

            if (session.selectedEntry.empty()) {
                context = ContextEnum::VaultSelected;
            } else {
                context = ContextEnum::EntrySelected;    
            }
            break;

        case ActionEnum::CreateEntry:
            confirmation = provider.getEntryController().handleEntryCreation();
            if (confirmation) {
                saveChanges();
            }
            break;

        case ActionEnum::DeleteEntry:
            confirmation = provider.getEntryController().handleEntryDeletion();
            if (confirmation) {
                saveChanges();
            }
            break;

        case ActionEnum::SelectField:
            if (!provider.getUtilityController().handleKeyboardInitialization()) {
                context = ContextEnum::VaultLoaded;
                break;
            }
            session.selectedField = provider.getEntryController().handleFieldSelection(session.selectedEntry);

            if (session.selectedField.empty()) {
                context = ContextEnum::VaultLoaded;
            } else {
                context = ContextEnum::FieldSelected;    
            }
            break;

        case ActionEnum::UpdateField:
            confirmation = provider.getEntryController().handleEntryUpdate(session.selectedIndex, session.selectedEntry, session.selectedField);
            if (confirmation) {
                saveChanges();
            }
            break;
        
        case ActionEnum::SendToUsb:
            provider.getUtilityController().handleUsbTyping(session.selectedField.getValue());
            break;

        case ActionEnum::UpdateSettings:
            provider.getUtilityController().handleGeneralSettings();
            break;
    }
}
void ActionDispatcher::saveChanges() {
    if (provider.getVaultController().handleVaultSave()) return;
    // Do not keep using uncommitted edits as though they reached the card.
    session.reset();
    context = ContextEnum::NoVault;
    provider.getView().topBar("Vault closed", false, false);
    provider.getView().subMessage("Changes not saved", 2500);
}
