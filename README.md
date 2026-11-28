# ESP32 Template

Starter project for ESP32 development with [PlatformIO](https://platformio.org/) and VS Code.

## Requirements

- [VS Code](https://code.visualstudio.com/)
- [PlatformIO IDE extension](https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide)
- [mise](https://mise.jdx.dev/) for the Python toolchain
- `ESP32-S3 N16R8` board

## Setup

### 1. Install mise

If mise is not installed yet:

```bash
curl https://mise.run | sh
```

See the [mise installation docs](https://mise.jdx.dev/getting-started.html).

### 2. Install the project toolchain

From the repository root:

```bash
mise install
```

This reads `mise.toml` and installs Python 3.12. `mise` uses a self-contained
`python-build-standalone` build that bundles `ensurepip`/`pip`, which
PlatformIO needs in order to create its virtual environment
(`~/.platformio/penv`). This avoids depending on the distro's `python3-venv`
package.

> If mise asks you to trust the repository config, run `mise trust` and retry.

### 3. Point PlatformIO at the interpreter

Run this **from the repository root** so the local `mise.toml` is used. It
prints the stable `bin` directory for the pinned Python 3.12 toolchain:

```bash
echo "$(dirname "$(mise where python)")/3.12/bin"
```

In VS Code, open **Preferences: Open User Settings (JSON)** and add the path printed above. For example:

```json
"platformio-ide.customPATH": "/home/you/.local/share/mise/installs/python/3.12/bin"
```

Reload the window: Command Palette → **Developer: Reload Window**. PlatformIO
prepends this directory to its `PATH` on every startup, so it finds the
interpreter without prompting. On first run it also creates
`~/.platformio/penv` and installs PlatformIO Core.

This is a per-machine setting: it is kept it in your user settings, not in this repository.

## Serial port: COM connector vs native USB

This template is configured to talk to the SOC through its **COM connector** —
the UART exposed through the on-board USB-to-UART bridge. On the ESP32-S3
DevKitC-1 that bridge is a CH343 chip, which Linux exposes as `/dev/ttyACM0`.

`platformio.ini` can pin the stable `by-id` path instead of the volatile
`/dev/ttyACM0` number:

```ini
upload_port  = /dev/serial/by-id/usb-1a86_USB_Single_Serial_5D61012410-if00
monitor_port = ${this.upload_port}
```

That path embeds the adapter's serial number, so **it is specific to this
machine/board**. On a different machine, run `pio device list` (or
`ls /dev/serial/by-id/`) and update both values, or delete the two lines to fall
back to PlatformIO's port autodetection.

Because `ARDUINO_USB_CDC_ON_BOOT` is left disabled, `Serial` goes to UART0
(GPIO43/44), which is wired to the bridge. That is why `pio device monitor` on
the COM port shows your `Serial.print` output — remember to call
`Serial.begin(115200)` in `setup()`, matching `monitor_speed`.

### Switching to the native USB port instead

The ESP32-S3 also has a native USB-OTG peripheral on the board's USB connector.
It enumerates as a *separate* `/dev/ttyACM*` device (USB VID:PID `303a:1001`,
typically `usb-Espressif_USB_JTAG_serial_debug_unit_...` under
`/dev/serial/by-id/`). To use it instead of the COM connector:

1. **Route `Serial` over USB** — uncomment the flag in `build_flags`:

   ```ini
   -DARDUINO_USB_CDC_ON_BOOT=1
   ```

   `ARDUINO_USB_MODE=1` is already supplied by the board definition, so only the
   CDC-on-boot flag is needed.

2. **Point the ports at the native USB device** — set `upload_port` and
   `monitor_port` to the `by-id` path of the `303a:1001` device, or remove both
   lines and let autodetection pick it.

3. **Expect to enter download mode manually** — the auto-reset circuit
   (DTR/RTS → EN/BOOT) is wired to the UART bridge, not to the native USB pins.
   With native USB you usually have to hold **BOOT**, tap **RESET**, release
   **BOOT** before uploading.

4. **Keep `monitor_speed` at 115200** — the USB CDC link is not baud-limited,
   but it must still match `Serial.begin()`.

One trade-off: with native USB you no longer see the ROM bootloader log, because
that output only goes to the UART bridge.

## Build and upload

Once PlatformIO Core is installed, use the PlatformIO toolbar or the VS Code
Command Palette (`PlatformIO: Build`, `PlatformIO: Upload`, etc.).

## Toolchain

The Python version is pinned in [`mise.toml`](mise.toml). Update it there, then run `mise install` again.
