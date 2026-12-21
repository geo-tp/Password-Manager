# Publishing 1.1.0 in the Cardputer catalog

GitHub distributes the **M5Launcher app only**. A separate standalone candidate has passed local file checks. M5Burner packaging, installation and recovery are still unverified. No public M5Burner listing has been confirmed.

## Prepare the standalone candidate privately

1. Start from the exact 1.1.0 source. Rebuild and check the default environment as described in [Release checks](RELEASE.md). Use the [K132 hardware review](K132-REVIEW.md) to check boot, storage and recovery. Keep a private backup. Never upload a dump of a personal device. It can include preferences, other applications and private data.
2. For this build, the PlatformIO environment reported the four components below. A clean, locally merged ESP32-S3 image was checked byte for byte against those files with erased-byte padding. It contains no exported device contents. The table describes offsets in the candidate file. It does not describe the installed M5Launcher layout.
3. Before using the uploader, confirm that the current M5Burner version accepts a single merged ESP32-S3 image starting at zero for the original Cardputer. Confirm the burn range and erase behavior. The [official publishing guide](https://docs.m5stack.com/en/uiflow/m5burner/publish) describes the fields but does not specify that mapping. If unclear, stop and verify with M5Stack.
4. Validate the exact standalone image and a recovery procedure privately on a spare original K132 with disposable data. It includes a bootloader and partition table and can replace M5Launcher and saved settings. Check cold boot, keyboard, display, SD save and reopen, lock, USB sample and rollback. Keep the listing private while testing.

| Standalone component | File offset | Length in bytes |
| --- | --- | ---: |
| Bootloader | `0x0000` | 15,104 |
| Partition table | `0x8000` | 3,072 |
| Initial OTA data | `0xe000` | 8,192 |
| 1.1.0 application | `0x10000` | 694,784 |

The local standalone candidate is 760,320 bytes. Its SHA-256 is `20dc6a0a35ada584ff2a6f1e7d9e3b2b559318236b6e0fcf9dd177fce0492d66`. Rebuilds can differ. The [GitHub app](1.1.0.md) is only the final component. Never select the app-only file for a standalone installation.

## Reproduce and verify the package

Use Python 3.12 and PlatformIO 6.1.18 in the same environment. The packaging tools were added after 1.1.0. To reproduce the firmware source, use this packaging branch with the same firmware, dependencies and build configuration as tag 1.1.0. A different build timestamp can change the app hash. The following commands perform no installation.

```sh
pio run -e m5stack-stamps3
python tools/check-build.py --standalone
python tools/check-build.py --verify-standalone .pio/build/m5stack-stamps3/standalone-test.bin
python tests/host/test_standalone.py
```

The tool checks PlatformIO's resolved offsets and image paths, the bootloader digest, the reviewed partition and OTA data, and the application header and digest. It invokes the platform's esptool, compares every byte including gaps, and writes `standalone-test.bin` and `standalone-test.json` under `.pio/build/m5stack-stamps3/`. The JSON lists the component hashes and positions. Use only outputs from a successful run. The verifier compares to the local build files, so keep the matching build for validation. Do not publish raw PlatformIO environment dumps, which can include private values.

### Exact 1.1.0 candidate

`CardPuter-Password-Manager-1.1.0-K132-standalone-UNTESTED.bin` matches the SHA-256 above. Bytes from `0x10000` through the end match the published 1.1.0 app. Esptool 4.11.0 validated both executable checksums and appended hashes for ESP32-S3, DIO, 80 MHz and 8 MB.

For a normal zero-based sector write, the image ends at `0x0B99FF` and erase coverage extends through `0x0B9FFF`. The merged file includes erased-byte padding over the candidate's entire NVS region (`0x9000–0xDFFF`). **Expect to lose settings and the existing launcher.** A full-chip erase would affect more. This is a calculation for this file only, not a promise about a particular uploader.

On 21 December 2026, the installed macOS M5Burner 3.0.0 desktop code showed a default single-file ESP write address of zero, with a separate erase operation and optional configuration paths. This was a static check. Neither the actual catalog flow nor the resulting device writes were tested. Confirm the selected installer's behavior and follow the [1.2 checklist](1.2-checklist.md) before distribution.

## Submit through M5Burner

1. After the GitHub release is public, check the tag, source and download while signed out. Get [M5Burner for your OS](https://docs.m5stack.com/en/download) and sign in with your M5Stack community account.
2. Select **USER CUSTOM → Publish** in the desktop app.
3. Fill in the listing below. Use your own clean cover photo showing the welcome screen. Keep serial numbers, passwords and personal details out of the picture.
4. Select only the independently verified standalone binary under **FirmWare**. Check the target again. Click **Upload**. Verify the visibility and version in your account. Use **Detail** for corrections. **Share** creates a code. A share code does not establish a public listing.
5. Once the image, recovery and listing are confirmed, use **Publish** to make the entry public. Open the [Cardputer catalog](https://burner.m5stack.com/device/cardputer) signed out, turn off **Official only** and search for your title. Verify the author, version and original device category. If missing, check the publicity status and device selection before uploading again.

| Field | Suggested value |
| --- | --- |
| Name | CardPuter Password Manager |
| Version | 1.1.0 |
| Device Type | Cardputer (original K132) |
| Github | https://github.com/umeshsairampabbisetty/CardPuter-Password-Manager |
| Description | Offline password manager for the original K132. Edit with Fn + Left/Right, set password visibility and test USB typing. Based on geo-tp’s Password Manager. Use dummy credentials only. Standalone install can replace M5Launcher. |

References include [M5Stack publishing](https://docs.m5stack.com/en/uiflow/m5burner/publish), [K132 hardware](https://docs.m5stack.com/en/core/Cardputer) and [Espressif image merging](https://docs.espressif.com/projects/esptool/en/release-v4/esp32s3/esptool/basic-commands.html#merge-binaries-for-flashing-merge-bin).
