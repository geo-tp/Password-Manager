# Cardputer Password Manager

Development branch for the original M5Stack Cardputer (K132, Stamp-S3), based on [geo-tp/Password-Manager v1.0](https://github.com/geo-tp/Password-Manager/tree/8fe00262fcfe7f83fc2712fdb9726a35e3e419f1). This offline app stores encrypted vaults on microSD and can type a selected field as a USB keyboard.

**Hardware testing is pending.** The application was cross-compiled and its input logic tested on a computer. Use disposable test data only. Keep a separate backup of existing vaults. No electrical changes, installation procedure, security audit or migration of existing credentials are included.

## What changed

- Typed text is rendered literally. Percent signs and shifted punctuation survive entry and display.
- M5Cardputer 1.1.1 resolves Shift before translating keys. The input handler tracks new key positions and ignores modifier releases.
- USB starts as a native HID keyboard during startup. Attaching a cable never triggers automatic typing.
- The selected host layout applies immediately and is restored at startup. An interrupted send stops with a message, without replaying any text.
- Searches and duplicate labels retain the selected record. A confirmed deletion removes only that record.

## Build and test

The PlatformIO environment is `m5stack-stamps3`. These commands build the application and run the computer-only regression suite from the repository root.

```sh
pio run -e m5stack-stamps3
sh tests/host/run.sh
```

The host script uses a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer. By default it reads the installed M5Cardputer and ArduinoJson sources from PlatformIO. To use separately downloaded releases, point `M5CARDPUTER_SRC` and `ARDUINOJSON_SRC` at their respective `src` directories. It never opens USB, microSD or a real vault. The separate upstream `test` directory includes device tests and is outside this host run.

See the [engineering log](docs/ENGINEERING.md) for the precise build, evidence and checks still required before any hardware trial.

## Check USB without a vault

Once a device build has been cleared for testing, use a blank local text document on a trusted host. Keep login fields, terminals and chat windows out of focus.

1. On the Cardputer, open **Settings → Keyboard**. Select the layout of the host's active physical keyboard. The Cardputer key legends and the host layout are independent.
2. Choose **Settings → USB test**. The screen previews a fixed sample. Focus the blank document on the host, then press **OK** on the Cardputer once.
3. Compare the entire line with `BbZzCcMm%5@#"?`. Expect exactly one copy and no trailing Enter. Back cancels the test.
4. If a symbol differs, check the active layout and Caps Lock first. For example, the US and UK PC layouts exchange the positions of `@` and `"`. On a Mac, Apple's British layout may differ from a British PC keyboard. Standard US on both sides makes a useful reference.

A USB data cable and a host that accepts a physical keyboard are required. Android also needs USB host support and the correct host role. Test each host separately.

| Screen message | Meaning |
| --- | --- |
| USB reports sent | The USB driver completed the reports. Check the focused document for the actual text. |
| USB host not ready | No ready keyboard endpoint was available. Check the cable, host role and device recognition. |
| Stopped - check field | A transfer failed or the USB session changed. Clear any partial text before initiating a fresh send. |
| Unsupported character | The selected layout cannot represent the entire field. No part of it was sent. |
| USB start failed | The USB stack failed to start. |
| Empty field | No text was available to type. |

## Using a disposable vault

Create a vault with dummy data, add an entry and reopen it from microSD. In **My Passwords**, select the entry, select **User**, **Pass** or **Note**, then check the displayed field and layout. With the intended document focused, press **OK** on the detail screen to send that field. The app emits keyboard events, keeps the clipboard untouched and sends no final Enter. Press **m** to edit.

Existing values are preserved. A literal `5` saved by an older version cannot be distinguished from a substituted `%`. The app never guesses or rewrites those values. Output is limited to printable ASCII that has a mapping in the chosen table. Keyboard layouts, modifier states, dead keys and host input methods still affect the result.

## Credits

Original application by [geo-tp](https://github.com/geo-tp/Password-Manager). See [LICENSE](LICENSE) and the notices in the bundled USB sources for their respective terms.
