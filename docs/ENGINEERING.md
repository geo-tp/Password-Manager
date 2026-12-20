# Engineering log

## 20 December 2026 · Keyboard and USB development build

**Status — bench testing pending.** The source targets the original K132 provisionally. No physical unit was identified, accessed, erased or flashed. No real vault or credential was used.

The source baseline is [v1.0](https://github.com/geo-tp/Password-Manager/releases/tag/v1.0), commit [8fe00262fcfe7f83fc2712fdb9726a35e3e419f1](https://github.com/geo-tp/Password-Manager/commit/8fe00262fcfe7f83fc2712fdb9726a35e3e419f1). GitHub's main archive carried this full commit ID. Its SHA-256 was `3e66609597ce2b0acccb25968b826ab15f9af1ba98827d004f2ebec6225c61eb`. No pending upstream pull requests were merged.

### Decisions and evidence

| Report | Evidence | Change |
| --- | --- | --- |
| [#2, percent and shifted symbols](https://github.com/geo-tp/Password-Manager/issues/2) | The original input code substituted 5 for percent. Display calls passed user strings to printf. | Use literal print calls and preserve the library character. Correct the Brazilian ABNT2 ampersand, slash, question mark, pipe and accent handling. |
| [#7, uppercase B](https://github.com/geo-tp/Password-Manager/issues/7) | [M5Stack 1.1.1](https://github.com/m5stack/M5Cardputer/releases/tag/1.1.1) fixes modifier ordering for Z, C, B and M. The earlier dependency range did not identify the exact library used for an installed binary. | Pin the corrected version. Track position changes using the official logical keyboard coordinates. Test both scan orders. |
| [#6, @ and quote](https://github.com/geo-tp/Password-Manager/issues/6) | The upstream driver retained its initial layout. A host layout mismatch can also swap symbols. The exact reporter's host layout is unknown. | Apply the saved and live choices to the active keyboard, default the first selection to US, show the layout and offer a sample before opening a vault. |
| USB stopped working across hosts | The board profile selects USB mode 1. The upstream app started USB late, waited a fixed time and discarded transfer failures. | Select native OTG, register HID before starting USB, check actual mount and endpoint status, propagate press and release failures and stop on session changes. |
| Wrong selection after filtering | A text comparison returned the first matching row. Empty results could be indexed. | Retain original indices, guard empty lists and cancellation, and remove a single confirmed row. Handle backing out of an SD directory before indexing it. |

The fourth open upstream item [#3](https://github.com/geo-tp/Password-Manager/issues/3) is a hardware-accessory question. No Bluetooth mode, automatic form submission, vault migration or cryptographic changes were added. The USB transfer uses on-screen feedback in place of the activity LED. The JSON calls were updated to their ArduinoJson 7 equivalents with the same storage keys.

### Build record

The PlatformIO CLI was unavailable in the build environment. The application was compiled and linked directly using Espressif's Xtensa ESP32-S3 GCC 8.4.0 (esp-2021r2-patch5), the official Arduino-ESP32 2.0.17 distribution and its ESP32-S3 flags and linker scripts. The [PlatformIO 6.13.0 board profile](https://github.com/platformio/platform-espressif32/blob/v6.13.0/boards/m5stack-stamps3.json) and the target-specific [builder](https://github.com/platformio/platform-espressif32/blob/v6.13.0/builder/main.py) supplied the board defaults and image settings. The configured PlatformIO build remains to be exercised independently.

- The selected board uses the `m5stack_stamp_s3` variant and `default_8MB.csv`. No PSRAM flag, custom partition table or bootloader change is used. The board profile lists QIO. The PlatformIO image rule normalizes QIO to DIO for this binary, at 80 MHz.
- The app uses C++17, native USB mode 0 and application-controlled startup with boot CDC, MSC and DFU disabled. The bundled HID stack is retained. Its low-level USBHID files match the selected Espressif core. Settings and test code use the same keyboard service as account fields.
- Compiler, core and esptool archives were checked against SHA-256 values in the Arduino package index. Libraries were obtained from official GitHub release tags. Their source ZIPs are packaged differently from Arduino registry ZIPs.
- The build produced two FastLED diagnostics about a compiler warning option and an unavailable parallel I2S driver. The app does not use the parallel I2S driver. The application sources compiled and linked after these dependency warnings.
- The app image contains no bootloader, partition table, OTA selection data or user vault. Its header and checksum establish file integrity only. Device compatibility, host behavior and credential security remain unverified.

| Source | Version or commit |
| --- | --- |
| [M5Cardputer](https://github.com/m5stack/M5Cardputer/tree/e0232804763d3e42d7e9be90e43cf6e1c9e7565b) | 1.1.1 |
| [M5Unified](https://github.com/m5stack/M5Unified/tree/a6256725481f1bc366655fa48cf03b6095e30ad1) | 0.2.13 |
| [M5GFX](https://github.com/m5stack/M5GFX/tree/53a7184601f3667b030ba141c58b87ce2acfaa2a) | 0.2.19 |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson/tree/82ad3befc9866884eab42027d02d9c38e5f105cb) | 7.3.2 |
| [FastLED](https://github.com/FastLED/FastLED/tree/a7dda768ea24c5b9a32fdd7835c7df4079f4076d) | 3.9.20 |

### Test record

The five host test groups passed with AddressSanitizer and UndefinedBehaviorSanitizer on Apple silicon. These tests use the real M5Stack key translator, the project's HID report generator, firmware selectors and ArduinoJson. Synthetic scans replace the physical keyboard. The USB endpoint, NVS and screen are simulated. No external USB, SD or authentication test occurred.

- All 95 printable ASCII characters, modifier order, key swaps and release suppression.
- All 95 US keyboard reports against an independent usage map, targeted UK, German and Brazilian cases, and a basic send check for all 11 layouts. Unsupported text is rejected before the first report.
- Startup failure, absent host, busy endpoint, key-down and key-up failures, reconnection, repeated letters and suppression of replay.
- Literal punctuation in text entry and JSON round trips, empty results, repeated names, row identity and field actions.
- Settings persistence, changing layout without rebooting, sample confirmation, cancellation and offline error reporting.

### Hardware gate

The [K132 documentation](https://docs.m5stack.com/en/core/Cardputer), [keyboard schematic, sheet 2](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/481/Sch_M5Cardputer.pdf), [Stamp-S3 schematic](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/522/Sch_M5StampS3_v0.2.pdf) and [M5Stack reader selection](https://github.com/m5stack/M5Cardputer/blob/e0232804763d3e42d7e9be90e43cf6e1c9e7565b/src/utility/Keyboard/Keyboard.cpp) distinguish the original keyboard from the Adv path. No GPIO assignment was changed. The [M5Stack USB example](https://github.com/m5stack/M5Cardputer/blob/e0232804763d3e42d7e9be90e43cf6e1c9e7565b/examples/Basic/keyboard/usbKeyboard/usbKeyboard.ino) and [Espressif keyboard example](https://github.com/espressif/arduino-esp32/blob/2.0.17/libraries/USB/examples/Keyboard/KeyboardMessage/KeyboardMessage.ino) establish the initialization order. The [ABNT2 reference](https://github.com/qmk/qmk_firmware/blob/master/quantum/keymap_extras/keymap_brazilian_abnt2.h) informed the additional symbol corrections.

Before any installation, confirm the exterior SKU and module, current firmware or launcher, and actual partition layout. Verify the intended installation method, exact image and destination, erase behavior, a known-good recovery image and a private backup. Check the board initialization and peripherals for the actual hardware. Require separate approval for any device write. No installation address is prescribed here.

| Bench test on a confirmed original K132 | macOS | Windows | Android with USB host support |
| --- | --- | --- | --- |
| Recognized as keyboard from cold boot | Pending | Pending | Pending |
| Settings sample printed exactly once | Pending | Pending | Pending |
| Change layout and restore after restart | Pending | Pending | Pending |
| No typing on attach, cancel or reconnect | Pending | Pending | Pending |
| Save, reopen and type a disposable entry | Pending | Pending | Pending |

Use a trusted local editor. Record only host OS, input source, cable/adapter, firmware checksum, on-screen result and the dummy sample. Never share a real vault, password, key or personal account in a bug report.
