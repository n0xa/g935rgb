# g935rgb - Standalone Logitech G935/G933 LED Controller

A lightweight, standalone tool for controlling LEDs on Logitech G935 and G933 gaming headsets. Written specifically for OpenBSD, but might work on other Unix-like systems. Based heavily on OpenRGB's Logitech Headphone module.

## Features

- **Solid colors** - Set logo and LED strip to any RGB color
- **Off mode** - Turn off LEDs completely
- **Simple CLI** - Easy command-line interface

## Limitations
- These models do not seem to support color-cycling or breathing/fading

## Requirements

- hidapi library
- C compiler (clang or gcc)

## Installation

### 1. Install dependencies

On OpenBSD:
```bash
pkg_add libhidapi
```

### 2. Build the tool

```bash
make
```

### 3. (Optional) Install system-wide

```bash
make install
```

Or just run it from the current directory with `./g935rgb`

## Usage

### Basic syntax

```bash
g935rgb <zone> <mode> [color]
```

### Zones

- `logo` - Logo LED on the headset
- `strip` - LED strip on the headset
- `both` - Both zones simultaneously

### Modes

- `off` - Turn off LEDs
- `solid <RRGGBB>` - Set solid color (hex RGB format)

### Examples

```bash
# Set logo to red
./g935rgb logo solid ff0000

# Set LED strip to green
./g935rgb strip solid 00ff00

# Set both zones to blue
./g935rgb both solid 0000ff

# Turn off all LEDs
./g935rgb both off

# Purple logo
./g935rgb logo solid ff00ff

# Cyan strip
./g935rgb strip solid 00ffff

# White both zones
./g935rgb both solid ffffff
```

## Permissions

### OpenBSD

On OpenBSD, you may need to run as root or set up device permissions:

**Option 1: Run as root**
```bash
doas ./g935rgb logo solid ff0000
```

**Option 2: Add hotplug rules** (if using hotplugd)

Create `/etc/hotplug/attach`:
```bash
#!/bin/sh
# Logitech G935 - VID 046D, PID 0A87
if [ "$DEVCLASS" = "3" ]; then
    chmod 660 /dev/uhid*
    chgrp wheel /dev/uhid*
fi
```

Make it executable:
```bash
chmod +x /etc/hotplug/attach
```

**Option 3: Use specific uhid device**

Find your device:
```bash
dmesg | grep uhidev
```

Change permissions:
```bash
chmod 666 /dev/uhid0  # Replace with your device number
```

### Linux

On Linux, you may need udev rules. Create `/etc/udev/rules.d/99-logitech-g935.rules`:

```
# Logitech G935
SUBSYSTEM=="usb", ATTR{idVendor}=="046d", ATTR{idProduct}=="0a87", MODE="0666"
# Logitech G933
SUBSYSTEM=="usb", ATTR{idVendor}=="046d", ATTR{idProduct}=="0a5b", MODE="0666"
```

Then reload:
```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

## How It Works

The G935/G933 uses a simple HID protocol with 20-byte packets:

- Byte 0-2: Header (0x11, 0xFF, 0x04)
- Byte 3: Command type
- Byte 4: Zone (0x00=logo, 0x01=strip)
- Byte 5: Mode (0x01=direct)
- Bytes 6-8: RGB color values
- Byte 9: Mode flags

The tool implements the same protocol as OpenRGB's LogitechG933Controller.

## Troubleshooting

### "Could not open Logitech G935/G933 headset"

- Make sure the headset is connected and powered on
- Check permissions (see Permissions section above)
- Try running with `doas` or `sudo`
- Verify the device appears: `lsusb` (Linux) or `usbdevs` (OpenBSD)

### "Failed to send packet after 3 retries"

- The device might be busy (volume control shares the same interface)
- Try running the command again
- Unplug and replug the headset

### Colors don't match what I expected

- Make sure you're using 6-digit hex RGB format (RRGGBB)
- Example: red=ff0000, green=00ff00, blue=0000ff

## License

GPL-2.0-or-later (same as OpenRGB)

Based on OpenRGB's LogitechG933Controller implementation.

## Credits

- OpenRGB project for protocol reverse engineering
- Edbgon and TheRogueZeta for the original G933 controller code
