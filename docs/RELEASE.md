# From a source checkout to a public release

This project is in development. A commit, a compiled app and a tested installation each answer different questions. Keep the release page empty until a maintainer can document the following checks.

## 1. Reproduce the build

Use a clean checkout of the candidate commit, Python 3.12 in a virtual environment, a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer, and Node.js. Run these commands from the repository root.

```sh
python -m pip install platformio==6.1.18
pio run -e m5stack-stamps3
sh tests/host/run.sh
node tests/host/usb-check.test.cjs
```

The [workflow](../.github/workflows/checks.yml) compiles and tests only. It has no release or device-write step. Check the Actions tab in the fork before relying on automated results. Only claim a pass after checking a completed run for the exact commit.

## 2. Establish a hardware baseline

Confirm the exterior SKU, module marking and original board against [M5Stack K132](https://docs.m5stack.com/en/core/Cardputer). Check the schematic and device library at the pinned revision. Record the boot environment, physical flash size and installed partition map. Preserve a private backup and a known-good recovery route. Review GPIO, power, USB and peripheral initialization. Do not extend support to v1.1 or Adv on the basis of a shared MCU.

Check which files are app images and which include a bootloader, partition map or OTA data. Verify exact destinations, offsets, erase behavior, rollback and recovery on a spare test setup before offering any installation method. A PlatformIO application binary alone cannot establish these facts.

## 3. Run the bench tests

Use disposable data and a spare microSD. Record board revision, commit, host OS and version, cable or adapter, host role, input source, firmware layout and observed result. Never publish passwords or raw vaults. The browser demo checks the result display only. A device test must use the physical Cardputer.

| Test on the same candidate | macOS | Windows | Android USB host |
| --- | --- | --- | --- |
| Recognized as keyboard on cold boot and reconnect | Pending | Pending | Pending |
| No text on connect, cancel or reconnect | Pending | Pending | Pending |
| USB test matches all 14 positions once with no Enter | Pending | Pending | Pending |
| Switch layouts and check restored setting after restart | Pending | Pending | Pending |
| Reopen disposable vault and type only the selected field | Pending | Pending | Pending |
| Interrupt the send and verify there is no automatic replay | Pending | Pending | Pending |

On the K132, create two disposable vaults. Switch between them, close manually, wait for timeout while editing and confirm neither vault inherits entries from the other. Verify no stale text is visible on wake. Test a full card and failed saves with disposable copies. Record results and the recovery steps.

### Interrupted save behavior

A save stages encrypted data in a sibling ending in `.vault.next`, closes it and verifies its contents in 256-byte chunks. When replacing a vault, the old file moves to `.vault.prev` before the verified file takes its name. A failed rename triggers an attempt to restore the old file. This sequence cannot guarantee survival of a power cut or filesystem damage.

- **Saved. Check .prev** means the new file was installed but the old copy could not be removed.
- **Check .next / .prev** means a recovery file exists or a cleanup step failed. Further saves stop while those siblings exist.
- **Changes not saved** means the session has closed. Unsaved edits are discarded.

If a save fails, stop editing. Preserve every version privately before attempting recovery. Never remove the only copy or attach any version to an issue. Verify recovery using disposable copies before authorizing a release.

## 4. Publish evidence alongside any release

Record the source commit, toolchain versions, supported SKU, exact filenames, byte counts and SHA-256 digests, installation path, rollback steps, test results and known limitations. Review vault handling independently before recommending real credentials. Keep unsupported features and hosts clearly labeled. Retain upstream credits, license and third-party notices.
