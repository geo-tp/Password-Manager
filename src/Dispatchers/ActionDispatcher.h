#ifndef APP_DISPATCHER_H
#define APP_DISPATCHER_H

#include <Providers/DependencyProvider.h>
#include <States/VaultSession.h>
#include <Enums/ActionEnum.h>
#include <Enums/KeyboardLayoutEnum.h>
#include <Enums/IconEnum.h>
#include <Enums/ContextEnum.h>
#include <vector>
#include <string>

class ActionDispatcher {
public:
    explicit ActionDispatcher(DependencyProvider& provider);

    void setup();
    void run();

private:
    DependencyProvider& provider;
    ContextEnum context; // Selection Context
    VaultSession session;

    // Méthodes privées
    ActionEnum determineActionByContext();
    void executeAction(ActionEnum action);
    void saveChanges();

    GlobalState& globalState = GlobalState::getInstance();
};

#endif // APP_DISPATCHER_H
