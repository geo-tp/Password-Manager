# CardPuter Password Manager

Offline password manager for the **original M5Stack Cardputer (K132, Stamp-S3)**. Choose a field and press OK to type it over USB. Connecting a cable alone never requests a transfer. The app stores encrypted vault files on microSD.

**Development preview · dummy data only.** The first K132 hardware test confirmed typing improvements. USB detection after battery startup remains open. SD recovery trials, broader host tests and independent security review are pending. Never type real passwords into the demo or attach a vault to a report.

[Offline demo](tools/USB-Check.html) · [Engineering log](docs/ENGINEERING.md) · [Fork comparison](docs/FORKS.md) · [Release checklist](docs/RELEASE.md)

## First hardware results

The tester ran the application image from [35d0af1](https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager/commit/35d0af1f223cdebd06cff71138bb350add7db76f) through [M5Launcher](https://github.com/bmorcelli/Launcher) on microSD. These are observations on one original K132.

| Test | Result |
| --- | --- |
| Enter uppercase letters and symbols | Tester reports corrected input, including capitals. Exact post-fix sample score pending. |
| Connect with the power switch off | Reported working connection order |
| Start on battery, then connect to Mac | **Open.** The USB test ends with `USB host not ready` after one software reconnect. |
| Windows and Android on this build | Separate confirmation pending |

The optional [USB startup experiment](docs/USB-PROBE.md) helps separate startup timing from later configuration problems. It has no effect on the default build. A normal PlatformIO upload can replace M5Launcher. The application image and a complete flash image have different contents. Read the [build review](docs/K132-REVIEW.md) before planning an installation.

## Try the demo without a Cardputer

Download [USB-Check.html](tools/USB-Check.html) using the file page’s download button. Open the saved HTML file locally in a browser. It works offline and needs no installation.

1. Select **Demo a layout mismatch**. Two keys should be marked wrong and the score should be 12 out of 14. This is a simulation of swapped `@` and `"` positions.
2. Select **Start fresh**. Type or paste only the fixed sample `BbZzCcMm%5@#"?` into the sample box. The score should be 14 out of 14.
3. Press Enter to trigger the extra-input warning. A host that submits a form after typing could produce a different outcome from a plain text editor.

The checker compares characters in this field only, discards the input text after each event and makes no network requests. It cannot tell a physical Cardputer from a keyboard or pasted text.

## What this fork adds

[geo-tp’s original application](https://github.com/geo-tp/Password-Manager/tree/8fe00262fcfe7f83fc2712fdb9726a35e3e419f1) provided vault storage, the on-device interface, password generation and USB keyboard support. This project focuses on making those features easier to test and recover.

| Problem | Change | Evidence |
| --- | --- | --- |
| Shift combinations and `%` produced incorrect text | Use the corrected M5Stack key translator, track key positions and render literal text | [95-character regression and modifier checks](tests/host/regression.cpp) |
| Desktop or phone receives unexpected text | Apply layout changes immediately, check USB readiness and stop interrupted sends without replay | [Offline checker](tools/USB-Check.html) and [sample tests](tests/host/usb-check.test.cjs) |
| Duplicate labels and empty search results | Keep the original row index and guard empty selections | [Selector](src/Selectors/VerticalSelector.cpp) |
| Stale values across vaults | Clear active records, selections and cached username on close and lock. Cancel idle prompts | [Vault session](src/States/VaultSession.h) |
| Failed SD save | Stage the file, compare every byte after close, then rename with a rollback attempt | [Fault simulations](tests/host/storage.cpp) |

No new vault format is introduced. Clearing program state does not guarantee physical erasure of RAM. SD recovery files may contain earlier encrypted data. Read the [recovery notes](docs/RELEASE.md#interrupted-save-behavior) before testing.

## Build and test

Use Python 3.12 in a virtual environment, Node.js and a C++17 compiler with sanitizers. From the repository root, build and run the computer-only checks. These commands never upload a firmware image.

```sh
python -m pip install platformio==6.1.18
pio run -e m5stack-stamps3
python tools/check-build.py
sh tests/host/run.sh
node tests/host/usb-check.test.cjs
```

The host script uses a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer. By default it reads the installed M5Cardputer and ArduinoJson sources from PlatformIO. To use separately downloaded releases, point `M5CARDPUTER_SRC` and `ARDUINOJSON_SRC` at their respective `src` directories. It never opens USB, microSD or a real vault. The separate upstream `test` directory includes device tests and is outside this host run.

See the [engineering log](docs/ENGINEERING.md) for the precise build, evidence and checks still required before any hardware trial.

## Check USB without a vault

Once a device build has been cleared for testing, use the local checker or a blank text document on a trusted host. Keep login fields, terminals and chat windows out of focus.

1. On the Cardputer, open **Settings → Keyboard**. Select the layout of the host's active physical keyboard. The Cardputer key legends and the host layout are independent.
2. Choose **Settings → USB test**. The screen previews a fixed sample. Focus the sample box or blank document on the host, then press **OK** on the Cardputer once.
3. Compare the entire line with `BbZzCcMm%5@#"?`. Expect exactly one copy and no trailing Enter. Back cancels the test.
4. If a symbol differs, check the active layout and Caps Lock first. For example, the US and UK PC layouts exchange the positions of `@` and `"`. On a Mac, Apple's British layout may differ from a British PC keyboard. Standard US on both sides makes a useful reference.

Test both connection orders with the same USB data cable. First connect with the switch off. Then try connecting after startup on battery. Check for keyboard recognition at the welcome screen and again after reconnecting. Android also needs USB host support and the correct host role.

If only `B`, `Z`, `C`, `M` and `%` fail in a manually entered test field, try the built-in sample. It bypasses the Cardputer editor. If it scores 14/14, enter the dummy sample again in a new field and compare. Text saved incorrectly by an older build stays unchanged.

| Screen message | Meaning |
| --- | --- |
| USB reports sent | The USB driver completed the reports. Check the focused document for the actual text. |
| Checking USB | No text was sent. The device waits for the host and tries one software reconnect if still unconfigured. |
| USB ready - retry | Focus the destination again and repeat the action. For the sample, reopen USB test. |
| USB paused | Check whether the host is awake and connected. |
| USB busy - retry | The host configured the device. Wait for the keyboard to become available. |
| USB retry failed | The USB stack could not complete a software reconnect. Check the physical connection. |
| USB host not ready | No ready keyboard endpoint was available. Check the cable, host role and device recognition. |
| Stopped - check field | A transfer failed or the USB session changed. Clear any partial text before initiating a fresh send. |
| Unsupported character | The selected layout cannot represent the entire field. No part of it was sent. |
| USB start failed | The USB stack failed to start. |
| Empty field | No text was available to type. |

## Using a disposable vault

Create a vault with dummy data, add an entry and reopen it from microSD. In **My Passwords**, select the entry, select **User**, **Pass** or **Note**, then check the displayed field and layout. With the intended document focused, press **OK** on the detail screen to send that field. The app emits keyboard events, keeps the clipboard untouched and sends no final Enter. Press **m** to edit.

The input changes do not repair previously saved text. A literal `5` saved by an older version cannot be distinguished from a substituted `%`. The app never guesses or rewrites those values. Output is limited to printable ASCII that has a mapping in the chosen table. Keyboard layouts, modifier states, dead keys and host input methods still affect the result.

## Contributing

Use the [USB report template](.github/ISSUE_TEMPLATE/usb-test.md) with synthetic results only. Keep personal details and account information out of issues. Document the host layout and distinguish browser simulations from physical test runs. See [how this project compares with other forks](docs/FORKS.md) for the roadmap.

## Credits

Original application by [geo-tp](https://github.com/geo-tp/Password-Manager). See [LICENSE](LICENSE) and the notices in the bundled USB sources for their respective terms.
