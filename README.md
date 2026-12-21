# CardPuter Password Manager

An offline password manager for the [original M5Stack Cardputer K132](https://docs.m5stack.com/en/core/Cardputer). Keep encrypted vault files on microSD, choose one field and press **OK** to type it over USB.

**1.1-beta1 focuses on keyboard input.** If you had trouble entering uppercase `B`, `Z`, `C`, `M` or the `%` symbol, this is the build to try.

[Releases](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/releases) · [Beta notes](docs/1.1-beta1.md) · [Offline typing check](tools/USB-Check.html) · [Build instructions](#build-from-source)

> [!WARNING]
> Use dummy data for this beta. USB detection can fail when you start on battery and connect the cable later. The working connection order on our test unit was to connect USB with the side switch **OFF**. Independent security review and physical SD recovery tests are still pending.

## Thank you

This fork exists because [geo-tp](https://github.com/geo-tp) built and shared the [original Password Manager](https://github.com/geo-tp/Password-Manager). Thank you for the vault design, microSD storage, on-device interface and USB typing support. The [original project write-up](https://www.hackster.io/geo-tp/password-manager-for-m5stack-cardputer-58799c) is a good place to see how those pieces fit together.

Three reports gave us specific characters to test. Thanks to [allyourbass](https://github.com/geo-tp/Password-Manager/issues/7) for the uppercase letters, [GG-93](https://github.com/geo-tp/Password-Manager/issues/2) for percent and [p0lymatic](https://github.com/geo-tp/Password-Manager/issues/6) for the swapped `@` and `"`. Thanks also to [mikeelucky](https://github.com/geo-tp/Password-Manager/issues/5) for raising cross-platform compatibility.

[M5Stack's M5Cardputer contributors](https://github.com/m5stack/M5Cardputer/releases/tag/1.1.1) fixed the four uppercase keys in the device library. This fork uses that release, tracks key changes in the application and tests the resulting input through USB keyboard reports.

<details>
<summary>Community projects and libraries we learned from</summary>

- [nongxl](https://github.com/nongxl/Password-Manager) explored keyboard utilities and multilingual input. [hrootzel](https://github.com/hrootzel/Password-Manager) explored staged saves and desktop tools.
- [pimentelleo](https://github.com/pimentelleo/Password-Manager) and [godevpy](https://github.com/godevpy/Password-Manager) shared keyboard and layout work. [keith-com-de](https://github.com/geo-tp/Password-Manager/pull/9) explored optional Enter and [andrzejsantocki](https://github.com/geo-tp/Password-Manager/pull/10) improved entry controls. We reviewed these projects as references. The [fork comparison](docs/FORKS.md) records what we examined.
- Thanks to [bmorcelli and the M5Launcher contributors](https://github.com/bmorcelli/Launcher) for the microSD workflow we used to test on hardware.
- The project builds on [Arduino-ESP32](https://github.com/espressif/arduino-esp32), [TinyUSB](https://github.com/hathach/tinyusb), [M5Unified](https://github.com/m5stack/M5Unified), [M5GFX](https://github.com/m5stack/M5GFX), [FastLED](https://github.com/FastLED/FastLED), [ArduinoJson](https://github.com/bblanchon/ArduinoJson) and [PlatformIO](https://platformio.org/).

</details>

## What changed in this fork

| Area | What you can expect |
| --- | --- |
| Uppercase and symbols | Shift combinations work for the four affected letters. Entering `%` preserves it instead of saving `5`. Text containing percent signs displays literally. |
| USB typing | Layout changes take effect immediately and persist across restarts. A built-in test types a fixed sample without opening a vault. |
| Interrupted sends | The app stops on a transfer failure or USB session change. It never queues a field for automatic replay or appends Enter. |
| Navigation | Filtering keeps the selected row even when names repeat. You can back out of an empty result list. |
| Auto-lock | Idle prompts cancel. Closing or locking a vault clears the active selection and cached entry state. |
| microSD saves | The app writes a temporary file and checks its contents before replacing the previous file. See [recovery behavior](docs/RELEASE.md#interrupted-save-behavior). |

A previous version may already have saved a different character. **Check old entries yourself.** The app cannot tell whether a stored `5` was intentional. It leaves existing values unchanged.

## Editing and privacy in 1.1-beta2-r3 (test build)

**Creating or editing an account password shows the full value.** Long printable passwords wrap across rows without adding line breaks. The caret still moves with Fn and the arrows.

Open **Settings → Pass mask**. Use Left or Right to choose a mode, press **OK** to save, or press **G0** to cancel. The setting applies across vaults and restarts.

| Choice | Saved account passwords | Master password |
| --- | --- | --- |
| 1, 2, 3, **5** (default), 10, 15, 30 or 60 seconds | Hidden until you press **v** on the Pass screen. Press **v** again to hide early. | Masked |
| Off (saved) | Visible in the field list and on the Pass screen | Masked |
| Off (all) | Visible in the field list and on the Pass screen | Visible during creation, confirmation and opening |

Both Off modes ask for confirmation. The vault still locks on inactivity. Check the setting before typing in a shared space. **OK** on the Pass screen still sends the selected value over USB, even when hidden. Check the active host window first. Usernames and notes remain visible.

Use disposable data only. The inherited vault format remains unchanged. See the [security policy](SECURITY.md) for limitations and reporting guidance.

In text fields and search, hold **Fn** and tap **Left** (`,`) or **Right** (`/`). Hold the combination to keep moving. The caret stays visible as long lines scroll. Release Fn to insert text at the caret. In fields that allow punctuation, comma and slash still type normally.

**DEL** removes the character to the left. When a fresh suggestion shows **DEL clears**, the first DEL clears the suggestion. Move the caret first to edit one character at a time.

Try **Settings → Editor test** without a vault or USB connection. Starting at the end of `Cardpter`, hold Fn and tap Left three times. Release Fn, type `u` and press **OK**. You should see **Correct!** for `Cardputer`. G0 cancels the exercise.

This candidate also fixes edits to identical entries in filtered lists. The owner verified the caret on the previous K132 build. [Hardware checks for this revision](docs/TESTING.md) are pending. The public 1.1-beta1 download does not include these changes.

## Try the beta on an original K132

In [Releases](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/releases), look for **1.1-beta1** and the single application file `CardPuter-Password-Manager-1.1-beta1-K132-app-only.bin`. The source archives are for development.

Our test setup used an original K132 with Stamp-S3 and M5Launcher on microSD. Keep your previous working image and a private backup. Use a spare test card. Confirm your launcher supports application images and has space before installing. The file omits the bootloader and partition table. **Do not write it at address zero or replace your launcher with a direct PlatformIO upload.** See the [K132 build review](docs/K132-REVIEW.md).

### Check typing without a vault

1. Open [USB-Check.html](tools/USB-Check.html) from a local download in a browser. A blank text document also works. Keep login forms and terminals out of focus.
2. Choose **Settings → Keyboard** and match the host's active keyboard layout. Start with US on both devices if available. Turn off Caps Lock on the host for this test.
3. Open **Settings → USB test**. Focus the sample box on the host and press **OK** once on the Cardputer.
4. Look for exactly `BbZzCcMm%5@#"?` with no extra Enter. If the result differs, note the positions. Never share a password, vault, serial number or account screenshot.

The offline checker makes no network requests. **Demo a layout mismatch** simulates swapped `@` and `"` positions. Its score of 12/14 only tests the checker.

### What we have tested

The original firmware scored 9/14 on one physical K132. The tester confirmed corrected uppercase entry on [the fork's earlier build](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/commit/35d0af1f223cdebd06cff71138bb350add7db76f). The full sample passed in simulation. A physical 14/14 score on this beta and separate Windows and Android results remain open.

When the Mac fails to recognize a battery-powered Cardputer, changing keyboard layouts will not restore the connection. The separate [USB probe](docs/USB-PROBE.md) showed `No USB setup`. We are tracking this separately from text entry. The beta uses normal USB startup.

<details>
<summary>USB messages and next steps</summary>

| Screen message | What to do |
| --- | --- |
| USB reports sent | Check the destination for the actual text. |
| Checking USB | Wait for one connection attempt. No text is queued. |
| USB ready - retry | Focus the destination again and repeat the action. |
| USB paused or USB busy - retry | Check that the host is awake and wait for the keyboard to become available. |
| USB host not ready | Check the data cable, host role and connection order. |
| USB start failed or USB retry failed | Record the message and the order in which you connected the device. |
| Stopped - check field | Clear any partial output before initiating a fresh send. |
| Unsupported character | The selected layout cannot represent the field. No part of it was sent. |
| Empty field | There was no text to type. |

</details>

## Build from source

Use Python 3.12 in a virtual environment, Node.js and a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer. Run these commands from the repository root.

```sh
python -m pip install platformio==6.1.18
pio run -e m5stack-stamps3
python tools/check-build.py
sh tests/host/run.sh
node tests/host/usb-check.test.cjs
```

The regular application is `.pio/build/m5stack-stamps3/firmware.bin`. These commands leave connected devices untouched. The [engineering log](docs/ENGINEERING.md) separates bench observations from host simulations. For dummy vault tests, see the [test guide](docs/TESTING.md).

## Contributing and license

Use the [USB report template](.github/ISSUE_TEMPLATE/usb-test.md) for reproducible results with dummy text. See the [release checklist](docs/RELEASE.md) for outstanding tests.

Original application © 2025. Distributed under the [MIT License](LICENSE). The bundled USB sources retain their own notices.
