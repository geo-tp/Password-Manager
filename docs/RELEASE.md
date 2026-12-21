# From a source checkout to a public release

The [1.1.0 release](1.1.0.md) provides one application image for educational use on the original K132. This checklist tracks the evidence still needed before recommending the app for real credentials. Keep the existing [1.1-beta1 release](1.1-beta1.md) available for rollback.

See the [1.2 test plan](1.2-checklist.md) for the next candidate and [standalone packaging](M5BURNER.md#reproduce-and-verify-the-package) for the separate merged image.

## 1. Reproduce the build

Use a clean checkout of the candidate commit, Python 3.12 in a virtual environment, a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer, and Node.js. Run these commands from the repository root.

```sh
python -m pip install platformio==6.1.18
pio run -e m5stack-stamps3
python tools/check-build.py
sh tests/host/run.sh
node tests/host/usb-check.test.cjs
```

For the independent host executable, use the Mbed TLS 2.28.10 checkout pinned in the [workflow](../.github/workflows/checks.yml). Build its library with `make -C "$MBEDTLS_ROOT/library" -j 2 libmbedcrypto.a`. Export `MBEDTLS_ROOT` as the absolute checkout path and run `CXX=clang++ sh tests/host/vault-roundtrip.sh`. This exercises the actual application vault service using disposable records in memory. It uses the host OS random source and has no access to a physical card.

The workflow compiles and tests only. It has no release or device-write step. Check the Actions tab in the fork before relying on automated results. Only claim a pass after checking a completed run for the exact commit.

See the [K132 candidate review](K132-REVIEW.md) for the local build results and open device checks.

## 2. Establish a hardware baseline

Confirm the exterior SKU, module marking and original board against [M5Stack K132](https://docs.m5stack.com/en/core/Cardputer). Check the schematic and device library at the pinned revision. Record the boot environment, physical flash size and installed partition map. Preserve a private backup and a known-good recovery route. Review GPIO, power, USB and peripheral initialization. Do not extend support to v1.1 or Adv on the basis of a shared MCU.

Check which files are app images and which include a bootloader, partition map or OTA data. Verify exact destinations, offsets, erase behavior, rollback and recovery on a spare test setup before offering a direct USB installer. A PlatformIO application binary alone cannot establish these facts.

## 3. Run the bench tests

For 1.1.0, complete the [editor checks](TESTING.md#check-the-editor) on a physical K132. Record the result of each check, including the duplicate entry after a real microSD save and reopen. Repeat the 14-character USB sample on this build. A simulated pass or an earlier build's score cannot fill a cell below.

Use disposable data and a spare microSD. Record board revision, commit, host OS and version, cable or adapter, host role, input source, firmware layout and observed result. Never publish passwords or raw vaults. The browser demo checks the result display only. A device test must use the physical Cardputer.

| Test on the same candidate | macOS | Windows | Android USB host |
| --- | --- | --- | --- |
| Recognized at welcome when connected with the switch off | Pending | Pending | Pending |
| Recognized at welcome when plugged in after startup on battery | Pending | Pending | Pending |
| Recognized after unplugging and reconnecting while powered | Pending | Pending | Pending |
| Failed request followed by connection needs a fresh confirmation | Pending | Pending | Pending |
| No text on connect, cancel or reconnect | Pending | Pending | Pending |
| USB test matches all 14 positions once with no Enter | Pending | Pending | Pending |
| Newly entered disposable sample matches all 14 after save and reopen | Pending | Pending | Pending |
| Switch layouts and check restored setting after restart | Pending | Pending | Pending |
| Reopen disposable vault and type only the selected field | Pending | Pending | Pending |
| Interrupt the send and verify there is no automatic replay | Pending | Pending | Pending |

Keep the host, layout and cable the same between connection orders. Record whether recognition was immediate or required recovery. A successful retry does not count as recognition at welcome. Compare the fixed Settings sample against a freshly typed disposable field. Record the mismatch positions separately.

On the K132, create two disposable vaults. Switch between them, close manually, wait for timeout while editing and confirm neither vault inherits entries from the other. Verify no stale text is visible on wake. Test a full card and failed saves with disposable copies. Record results and the recovery steps.

### Interrupted save behavior

A save stages encrypted data in a sibling ending in `.vault.next`, closes it and verifies its contents in 256-byte chunks. When replacing a vault, the old file moves to `.vault.prev` before the verified file takes its name. A failed rename triggers an attempt to restore the old file. This sequence cannot guarantee survival of a power cut or filesystem damage.

- **Saved. Check .prev** means the new file was installed but the old copy could not be removed.
- **Check .next / .prev** means a recovery file exists or a cleanup step failed. Further saves stop while those siblings exist.
- **Changes not saved** means the session has closed. Unsaved edits are discarded.

If a save fails, stop editing. Preserve every version privately before attempting recovery. Never remove the only copy or attach any version to an issue. Verify recovery using disposable copies before authorizing a stable release.

## 4. Publish evidence alongside any release

Record the source commit, toolchain versions, supported SKU, exact filenames, byte counts and SHA-256 digests, installation path, rollback steps, test results and known limitations. Review vault handling independently before recommending real credentials. Keep unsupported features and hosts clearly labeled. Retain upstream credits, license and third-party notices.
