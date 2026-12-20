#ifndef USBSERVICE_H
#define USBSERVICE_H

#include <Arduino.h>
#include <USB.h>
#include <USBHIDKeyboard.h>
#include <string>

class UsbService {
public:
    enum class Result { Sent, NotReady, Unsupported, Interrupted, Empty };
    enum class Link { Ready, Suspended, Busy, NoHost, Failed };

    bool begin();
    bool isReady();
    Link retryConnection();
    void setLayout(const uint8_t* newLayout);
    Result sendString(const std::string& text);

private:
    USBHIDKeyboard keyboard;
    const uint8_t* layout = KeyboardLayout_en_US;
    bool initialized = false;
    bool listening = false;
};

#endif
