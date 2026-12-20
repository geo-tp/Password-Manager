# K132 installation and recovery review

21 December 2026 · Firmware source `35d0af1` on `fix/usb-hot-plug`. Initial application test reported. Recovery unverified. This record describes a local build, **not an installation recipe**.

## Bench status

The owner confirmed the first-generation K132 and explicitly excluded v1.1. This identification is owner-reported. A USB chip ID alone cannot distinguish these revisions. The tester reports running the app-only image through M5Launcher from microSD. Launcher version, physical flash capacity, installed partition map and backup remain unverified. The standard upload table below does not describe the launcher installation.

## What the build would replace

PlatformIO Core 6.1.18, Espressif32 6.13.0, Arduino-ESP32 2.0.17, environment `m5stack-stamps3`. The local `pio run -e m5stack-stamps3 -t envdump` output identified four files in the normal esptool upload. The table records inclusive sector ranges for these exact sizes. It says nothing about the layout already on a device.

| File | Bytes | Affected sectors, inclusive | Role |
| --- | ---: | --- | --- |
| bootloader.bin | 15,104 | 0x000000–0x003FFF | Second-stage bootloader |
| partitions.bin | 3,072 | 0x008000–0x008FFF | Partition map |
| boot_app0.bin | 8,192 | 0x00E000–0x00FFFF | OTA selection data |
| firmware.bin | 685,552 | 0x010000–0x0B7FFF | App in the candidate's first slot |

The standard upload uses sector erasure without a full-chip erase flag. It can still replace an installed launcher and change how existing data is interpreted. The app file alone omits the other three images. Do not assume any particular launcher supports it. Two OTA slots do not guarantee rollback.

Espressif's partition decoder verified the binary table. The first 3,342,336-byte app slot fits this image. The second slot starts at 0x340000. The last partition ends at the 8 MiB boundary. Esptool 4.11.0 verified both image checksums and appended hashes and reported ESP32-S3, DIO, 80 MHz and 8 MB. Local app SHA-256 is `a0e791b353bec281c094581af4598468673b45fc69e539a9befc80c9a1e513f2`. A rebuild may differ. The digest identifies this file and does not authenticate a publisher.

After building, run `python tools/check-build.py` with the same PlatformIO core directory. This offline check prints file hashes and rejects unexpected tables, OTA data, region sizes, image headers or appended digests. Recheck the resolved upload settings separately whenever the configuration changes.

## Board review

The [K132 pin table and schematics](https://docs.m5stack.com/en/core/Cardputer) agree with the project's SD configuration and the classic M5Cardputer 1.1.1 keyboard reader. M5GFX 0.2.19 uses the display pins in that table. M5Unified 0.2.13 maps the original Cardputer RGB to GPIO21, matching the inactivity indicator. The build uses native USB mode 0 without a PSRAM flag. Board detection at runtime remains untested. No assumption about a spare USB power-sensing pin is required.

## Before any direct USB installation

1. Confirm original K132 and Stamp-S3 from the exterior. Stop if the label differs. Record whether this app currently runs through a launcher, a standalone installation or an unknown method.
2. With the device off, set the real vault microSD aside and disconnect external accessories. For a confirmed K132, follow the manufacturer's Download Mode section. Check that the ROM USB port appears before attempting any flash operation. Entering download mode by itself does not install firmware.
3. Check the physical chip, flash capacity, security state and installed partition map read-only. If reads are restricted, stop. Do not change eFuses, disable protections or force a write.
4. Before any replacement, make a private full-flash backup outside this repository and verify against a second read on the same board. Keep the microSD backup separate. Do not upload either backup. Record the installed launcher or firmware source, version and recovery steps. Confirm a same-device restore path compatible with the existing security state.
5. Compare the installed map and boot selection against the candidate. Select a supported installation method, show its exact write and erase scope, then obtain explicit confirmation. No method has been cleared for this unit.
6. If a candidate fails, stop repeated attempts. Return to the verified ROM connection and use the prechecked recovery method for that device. A factory app cannot recover a previous launcher, settings or vault. Neither restoration nor a physical installation has been tested.

References include [Espressif sector erase and readback behavior](https://docs.espressif.com/projects/esptool/en/release-v4/esp32s3/esptool/basic-commands.html), [Arduino's build script](https://github.com/espressif/arduino-esp32/blob/2.0.17/tools/platformio-build.py) and [PlatformIO's upload builder](https://github.com/platformio/platform-espressif32/blob/v6.13.0/builder/main.py).
