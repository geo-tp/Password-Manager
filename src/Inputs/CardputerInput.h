#ifndef CARDPUTER_INPUT_H
#define CARDPUTER_INPUT_H

#include <cstdint>
#include <M5Cardputer.h>
#include "IInput.h"

namespace inputs {

class CardputerInput : public IInput {
public:
    char handler() override;
    void waitPress() override;

private:
    uint64_t previousKeys = 0;
};

}

#endif // CARDPUTER_INPUT_H
