#ifndef CARDPUTER_INPUT_H
#define CARDPUTER_INPUT_H

#include <cstdint>
#include <M5Cardputer.h>
#include "IInput.h"

namespace inputs {

class CardputerInput : public IInput {
public:
    char handler() override;
    char editKey() override;
    void waitPress() override;

private:
    char readKey(bool editing);
    char repeating = KEY_NONE;
    uint32_t repeatStart = 0;
    uint32_t repeatDelay = 0;
    uint64_t previousKeys = 0;
};

}

#endif // CARDPUTER_INPUT_H
