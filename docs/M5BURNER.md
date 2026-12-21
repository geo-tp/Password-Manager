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
