# USB startup experiment on the original K132

**Question.** Does the Mac recognize the keyboard if the app waits until the cable is connected to start USB? The normal build starts it before the welcome screen. The optional build adds a prompt before the same keyboard driver starts. It does not reconfigure pins, reset the host, open a vault or type during the probe.

**First result on the original K132.** After starting on battery and connecting to the Mac, the tester saw `No USB setup` on the probe screen. Delaying startup did not resolve recognition on this attempt. The screen alone cannot identify the cause. This experiment stays separate from 1.1-beta1.

## Compare both connection orders

Keep the computer, cable, adapter and port unchanged. Use only a build already approved for your installation method. Leave real vaults off the test card.

1. Start the probe build on battery with USB unplugged. Wait for **Plug in, then OK**.
2. Connect the data cable to the awake Mac. Press OK once on the Cardputer. Leave this screen open for at least five seconds. Note the final message and whether the Mac lists the device as a keyboard.
3. Press OK again to continue to the normal welcome screen. If the link is ready, use **Settings → USB test** with a blank document focused and record the sample score. This needs a separate confirmation.
4. Repeat from startup with USB already attached as the control. Record any difference. If the probe succeeds, repeat the battery-first case to check that it is reproducible.

| Message | Interpretation |
| --- | --- |
| USB ready | USB configured, awake and keyboard endpoint ready. Check the host separately. |
| No USB setup | TinyUSB currently reports no initial host traffic since bus reset. This cannot prove that a cable is absent. |
| Setup pending | TinyUSB reports host contact without a completed configuration. |
| HID busy | USB is configured but the keyboard endpoint is unavailable. |
| USB paused | USB is suspended. |
| USB start failed | The local stack failed to start. |

The state is live and may change. It is not a packet trace or voltage reading. A success with delayed startup would support a timing explanation. A persistent failure still needs isolation. [Espressif's self-powered USB guidance](https://docs.espressif.com/projects/esp-iot-solution/en/latest/usb/usb_overview/usb_device_self_power.html) explains why a battery-powered ESP32-S3 cannot infer cable power from USB configuration alone. No extra sensing pin is assumed.

## Build only

Use the [same dependencies](RELEASE.md#1-reproduce-the-build) as the default application. These commands run offline checks after compilation and have no upload step.

```sh
pio run -e k132-usb-probe
python tools/check-build.py --env k132-usb-probe
```

The optional app image is `.pio/build/k132-usb-probe/firmware.bin`. The default environment remains `m5stack-stamps3`. Keep the previously working app available. The [K132 review](K132-REVIEW.md) describes the risk of replacing an existing launcher through direct upload.
