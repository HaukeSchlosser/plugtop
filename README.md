# Plugtop

A simple C library for monitoring and querying USB devices on Linux using systemd's sd-device API. This project demonstrates practical usage of libsystemd-dev for device management.

## Features

-  **List devices** - Enumerate all USB devices in the system
-  **Query devices** - Get detailed information about specific devices
-  **Monitor events** - Real-time monitoring of device add/remove/change events

## Building

```bash
make
```

## Usage

### Find all USB devices

```c
#include "plugtop.h"

plugtop_find_devices("usb");
```

### Query specific device

```c
plugtop_read_device_info("/sys/devices/platform/.../usb1/1-1");
```

### Monitor USB events (blocking)

```c
plugtop_listen_devices("usb");  // Press Ctrl+C to stop
```

## Demo Program

```bash
# List all USB devices
make run

# Query specific device
./build/libplugtop /sys/devices/.../usb1/1-1
```

## API Reference

| Function | Description |
|----------|-------------|
| `plugtop_find_devices()` | Lists all devices matching the given subsystem. Pass `NULL` to list all devices. |
| `plugtop_listen_devices()` | Monitors device events in real-time. This function blocks until interrupted. |
| `plugtop_read_device_info()` | Displays detailed information about a specific device given its syspath. |

## Dependencies

- systemd (libsystemd-dev)
- Linux kernel with sysfs support

## Output Example

```
┌─ Device Event ─────────────────────────────────────
│ Action:  [add]
│ Device:  1d6b:0003 (Linux Foundation 3.0 root hub)
│ Class:   0x09 (Hub)
│ Serial:  0000:01:00.0
│ Path:    .../usb2
└────────────────────────────────────────────────────────
```

## License

This project is licensed under the **GPL-3.0**.