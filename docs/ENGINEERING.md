# Engineering log

## 21 December 2026 · Standalone K132 packaging

Added local packaging, a component manifest, an independent comparison against the build files and CI regression tests. No firmware source changed. The [standalone candidate](M5BURNER.md) includes the byte-identical published 1.1.0 app. Five packaging tests passed locally, along with the USB checker, 23 sanitizer groups, the disposable vault round trip and checks of both build variants. The experimental USB probe is excluded from packaging.

The [1.2 test plan](1.2-checklist.md) separates launcher and standalone results. No device was written. Hosted CI for this change, physical recovery, direct installation, cross-host USB testing and independent security review are pending.

## 21 December 2026 · 1.1.0 release preparation

The owner reported that 1.1-beta2-r3 worked as expected on the original K132. [GitHub checks for cf283c6](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/actions/runs/50814905977) passed. The only change to firmware source since that test was the welcome-screen version. The app was rebuilt locally. Both PlatformIO environments passed image checks. The offline checker, 23 sanitizer test groups and the encrypted host round trip passed. No device was flashed during release preparation.

See [the release notes](1.1.0.md) for the exact downloadable app and digest. The separate merged image was checked offline only. It is excluded from the GitHub release. See [M5Burner preparation](M5BURNER.md). Physical recovery, the host matrix and independent security review remain open.

## 21 December 2026 · 1.1-beta2-r3 visibility settings

The device-wide Pass mask preference defaults to five seconds. Timed modes start hidden and support manual hiding. Both Off choices require confirmation. Only Off (all) shows master password input. Account password entry and edits are always visible. Printable account passwords up to 128 characters wrap visually without changing the saved text. No vault format or USB startup changes.

Local checks passed for both PlatformIO environments, the offline USB checker, 23 sanitizer test groups and the encrypted host round trip. Host tests cover every supported timer, wraparound, menu cancellation, both Off modes, invalid and failed preference writes, generated text and 0–128 character caret bounds. Two inherited FastLED warnings remain. Physical display fit, saved settings after a device reboot and hosted checks for this revision remain pending.

The local K132 app-only test file is 694,800 bytes. SHA-256 is `f6b80be4a29330f374d8464b28feb18d07a7b9d39fd37bf81851f2c7123a4d5e`.

## 21 December 2026 · 1.1-beta2-r2 privacy and storage checks

The owner confirmed working caret movement on the first beta2 candidate, commit [0616cbf](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/commit/0616cbf). Its [hosted checks passed](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/actions/runs/50804695181). The owner also observed the battery-first USB problem in M5Launcher. Its cause remains unconfirmed. The revised application leaves USB initialization unchanged.

R2 masks password prompts, makes saved-password display temporary, blocks sends while locked, allows cancellation in three settings screens and ignores invalid stored brightness. The loader checks both JSON collections before replacing session data and preserves saved modification times. Incomplete or unsupported records may be rejected. The binary reader checks that the initial allocation can fit. This check does not guarantee sufficient memory for a complete large vault. The existing vault writer and cryptographic format are unchanged.

Local results include 21 sanitizer groups, the offline checker, both PlatformIO targets and image validation. Simulations covered 769 short-write cutoffs, four restart states, failed cleanup and malformed or truncated documents. A separate test used the production vault controller and CryptoService with host Mbed TLS 2.28.10, OS randomness and in-memory storage. It verified two disposable vaults, a rejected incorrect password, duplicate edits, reopening and unsuccessful saves. These are functional checks. See the [security policy](../SECURITY.md) and [physical checks](TESTING.md).

The local K132 application image is 691,920 bytes. SHA-256 is `0d6d1edb208c4ac1926d8b67d6e03d053fee541b577e6b7b31a365e017b98229`. R2 still needs hosted CI, physical SD and host tests, and independent security review.

## 21 December 2026 · 1.1-beta2 editor candidate

Based on 1.1-beta1 at `f519c57`. The editor reads Fn and the unshifted comma and slash positions from the pinned M5Cardputer 1.1.1 keyboard driver. Text and search prompts now share a scrolling caret, with repeat after 400 ms and every 85 ms thereafter. A movement ends the clear-on-first-delete shortcut on suggested passwords. Settings includes a local exercise with no USB output. Filtered edits preserve the original entry index and reject a mismatched row before updating it.

All 17 local host test groups passed with sanitizers, including exhaustive cursor positions through 128 bytes, input ordering, duplicate entry serialization and simulated SD failures. The offline USB checker passed. The default and optional probe environments compiled and passed the local build checks and esptool image validation. The default K132 application image is 688,832 bytes, SHA-256 `1eb044176c5b4ddf4b19ceb62d391608ec5aa3a032d77bb697b499529d5bac88`. This identifies the local test file. A rebuild may have a different hash.

Pending on this candidate are hosted CI, [physical editor and microSD checks](TESTING.md), the [USB test matrix and recovery checks](RELEASE.md) and independent security review. USB startup is unchanged. Battery-first attachment remains unresolved. The public 1.1-beta1 release is unchanged.

## 21 December 2026 · 1.1-beta1 preparation

The owner tested the optional probe on the K132 and reported `No USB setup` after connecting to a Mac. This does not establish the electrical cause. The standard build remains the [only beta download](1.1-beta1.md). Its welcome screen identifies the beta and credits the original creator. No change to the input, USB transfer or vault code since the previous default build.

The [Linux check on 9a1cca0](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/actions/runs/50678453566) reported seven errors stemming from a missing declaration of `uint32_t`. The time conversion header now includes `<cstdint>` directly and uses `std::uint32_t` in declarations and definitions. An isolated header compilation, both PlatformIO builds, image checks, twelve sanitizer test groups and the offline checker passed locally. Verify the hosted check on the release commit separately.

## 21 December 2026 · First physical test of the fork

The owner of an original K132 installed the app-only build from `35d0af1` using M5Launcher and microSD. The owner reports the typing corrections worked, specifically uppercase input. A measured post-fix score has not been supplied. With battery startup followed by USB connection to the Mac, **Settings → USB test** ended in `USB host not ready`. This supersedes the earlier pending hardware notes for these observations only.

That message follows a failed readiness check and one software reconnect. The firmware still saw no configured host at the last check. It cannot establish whether the host saw attachment, whether the cable carried setup traffic or how M5Launcher affected startup. The [optional USB probe](USB-PROBE.md) changes when the application starts USB and reports bus state without typing. The default build retains its original startup behavior.

The [GitHub run for 35d0af1](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/actions/runs/50674447623) passed the browser checker and the firmware build. The Linux host test step failed. The cause and a passing replacement run remain open. The optional probe build passed the local image checks (686,288 bytes, SHA-256 `4104447427ca9c7459c1086266d170d4917382547c82d52247bc1be352dc61ae`). Twelve host test groups passed locally, including simulated setup, suspend, failure and no keystrokes from the probe. Probe hardware test pending.

## 21 December 2026 · USB connection order and the 9/14 result

**Reported on the original firmware.** On a Mac the keyboard was recognized when plugged in with the switch off, but went unrecognized when plugged in after startup. In the successful order, the local checker showed 9/14. The user could not enter `B`, `Z`, `C`, `M` or `%` on the Cardputer. Those five positions differed. The exact installed binary, physical SKU, enumeration stage and received characters are unverified.

**Follow-up on connection order.** The tester reports that after starting on battery, connecting later failed on every host tried, even after waiting. Keep this separate from the 9/14 result obtained with a working connection. A longer delay alone is unlikely to address the reported behavior. This is an original-firmware observation. No bench result has been reported for `35d0af1`.

**Mac USB device list.** With the original firmware running before connection, the tester saw no Cardputer entry in System Information → Hardware → USB. The host did not list a device during this check. The observation cannot distinguish an absent attach signal from a failed enumeration. Keyboard layouts and the sample checker only affect later stages. For the candidate, record initial recognition separately from any recovery after pressing OK.

Compare the host USB device list with the same cable, port and dummy field in both connection orders. Refresh it after field selection. Record whether the device is absent, present without a usable keyboard, or recognized and typing. No serial numbers or vault data are needed. The [Cardputer](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/481/Sch_M5Cardputer.pdf) and [Stamp-S3](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/522/Sch_M5StampS3_v0.2.pdf) schematics alone do not establish the runtime failure. Do not assume a free USB power-sensing GPIO.

- [Upstream input](https://github.com/geo-tp/Password-Manager/blob/8fe00262fcfe7f83fc2712fdb9726a35e3e419f1/src/Inputs/CardputerInput.cpp) replaces percent with 5. [M5Cardputer 1.1.1](https://github.com/m5stack/M5Cardputer/releases/tag/1.1.1) addresses those four uppercase letters. The previous development branch already preserves percent and pins that library. No existing field is rewritten.
- In [upstream SelectField](https://github.com/geo-tp/Password-Manager/blob/8fe00262fcfe7f83fc2712fdb9726a35e3e419f1/src/Dispatchers/ActionDispatcher.cpp), keyboard initialization happens on field selection. This can explain missing recognition earlier in startup. It does not establish why a given Mac failed after attachment. This fork starts USB before the welcome screen.
- [UsbService](../src/Services/UsbService.cpp) checks TinyUSB configuration, suspend state and the HID endpoint. A user request that fails before any report gives the host up to 1.5 seconds to settle. If still unmounted and awake, the app requests one software detach, waits 100 ms, reconnects and checks for up to another 1.5 seconds. These are application timing choices. The app never infers cable presence from a timeout. No periodic reset, wake request, queued text or automatic replay. An interrupted transfer skips this recovery path.
- Checked the ESP32-S3 TinyUSB device API in Arduino-ESP32 2.0.17 and the linked connect/disconnect functions in the ELF. No changes to pins, storage, partitions or USB descriptors. The connection mechanism remains a candidate until [bench tests](RELEASE.md#3-run-the-bench-tests) confirm both orders on each host.

PlatformIO built the Stamp-S3 candidate using 685,185 application bytes and 36,088 static RAM bytes. The 685,552-byte app image passed offline checksum and hash checks. All eleven native test groups passed under address and undefined-behavior sanitizers. Simulated logical key positions passed through the real M5 keyboard library, prompt, JSON and US keyboard mapping with 14/14 expected press and release pairs. The fake USB endpoint cannot test bus signaling, host recognition or OS keyboard translation. The offline checker test distinguishes the reported positions from other nine-match cases.

## 21 December 2026 · Vault isolation and release preparation

**Status — software checks passed locally. Physical tests remain open.** This continues [the published keyboard changes](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/commit/e2bbadee39daf9986333ad31e5b111d969d03ad8). The earlier 20 December build notes below document the initial toolchain. They are superseded for this revision by the PlatformIO build here.

### Engineering decisions

- A closed vault could leave the entry list and username suggestion populated. [VaultSession](../src/States/VaultSession.h) now drops the active selection, repositories, username, vault path and password together. Closing or timing out leaves keyboard preferences intact. The lock screen replaces the last display before waiting for a wake gesture. The app makes no claim to zero every RAM copy.
- Text and confirmation prompts now observe inactivity. A timed-out prompt returns without accepting OK or sending a field. A timeout during vault creation cancels the operation.
- Previously, opening the active file for writing could truncate it before a partial write was detected. [VaultStorage](../src/Services/VaultStorage.h) stages the encrypted data, checks the write count and reads the entire result in 256-byte chunks. It attempts rollback after a failed swap. A failed save closes the session and discards unsaved edits. Existing recovery siblings block replacement. See [failure messages](RELEASE.md#interrupted-save-behavior).
- No changes to the encryption scheme, on-disk field names, device pin assignments or partition map. The [K132 SD table](https://docs.m5stack.com/en/core/Cardputer) still matches the selected configuration. The [Arduino-ESP32 filesystem implementation](https://github.com/espressif/arduino-esp32/tree/2.0.17/libraries/FS/src) supplies the file API. Byte comparison after close does not establish durability across power loss.
- The [offline USB checker](../tools/USB-Check.html) separates an exact sample from a partial send, mismatched layout or extra Enter. Its simulated mismatch uses no device. The checker has no storage or network dependency.
- A [fork review](FORKS.md) informed the feature choices. USB typing remains explicit, with no final Enter. BLE and bulk import are deferred.

### Build and test record

PlatformIO Core 6.1.18, Python 3.12, Espressif32 6.13.0, Arduino-ESP32 2.0.17 and Xtensa GCC 8.4.0 built the `m5stack-stamps3` environment on Apple silicon. PlatformIO could not resolve M5GFX 0.2.19 by registry version, so the configuration now downloads [the exact official release commit](https://github.com/m5stack/M5GFX/tree/53a7184601f3667b030ba141c58b87ce2acfaa2a). The compiler resolves the bundled USB keyboard driver. Two FastLED warnings concern an unknown warning option and an unused parallel I2S driver.

| Check | Local result |
| --- | --- |
| PlatformIO size report | 684,701 of 3,342,336 application bytes and 36,088 of 327,680 static RAM bytes. Peak heap and stack use are unmeasured. |
| Application file | 685,072 bytes. Espressif esptool 4.11.0 identified ESP32-S3, DIO, 80 MHz and 8 MB. The image checksum and appended hash passed. |
| Native regression suite | Eight groups passed with AddressSanitizer and UndefinedBehaviorSanitizer, including the five original groups below plus prompt timeouts, vault state isolation and simulated storage faults. |
| Offline checker | Node test passed. Browser checks with simulated text gave 12/14 for the layout demo, 14/14 for the fixed sample, and an extra-input warning for Enter. Checked desktop width and a 360-pixel-wide viewport. |
| Physical K132, SD, USB hosts and GitHub-hosted automation | Pending. No real vault or installation was used. |

A browser match does not establish HID delivery from hardware. Use the [release checklist](RELEASE.md) to record each test independently before supporting installations.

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
