#ifndef PLUGTOP_H
#define PLUGTOP_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Find and list all devices matching the given subsystem.
 * 
 * Enumerates all devices in the system that match the specified subsystem
 * (e.g., "usb", "block", "net") and prints their syspaths to stdout.
 * If subsystem is NULL, lists all devices in the system.
 * 
 * @param subsystem  Subsystem filter (e.g., "usb", "block") or NULL for all
 * 
 * @return 0 on success, negative error code on failure
 * 
 * @note Output format: "Device found: <syspath>"
 */
int plugtop_find_devices(       
    const char* subsystem
);

/**
 * @brief Monitor and listen for device events in real-time.
 * 
 * Sets up a udev device monitor and listens for device events (add, remove,
 * change) matching the specified subsystem. Runs an event loop that blocks
 * until interrupted (e.g., Ctrl+C). Each event triggers a callback that
 * prints detailed device information.
 * 
 * @param subsystem  Subsystem filter (e.g., "usb") or NULL to monitor all
 * 
 * @return 0 on clean exit, negative error code on failure
 * 
 * @note This function blocks until the event loop is terminated
 * @note Prints formatted device information for each event
 */
int plugtop_listen_devices(
    const char* subsystem
);

/**
 * @brief Read and display information about a specific device.
 * 
 * Loads device information from a given syspath and displays detailed
 * information including USB vendor/product IDs, device class, serial number,
 * and other properties if available. Uses the same output format as the
 * event monitor.
 * 
 * @param device_path  Full syspath to device (e.g., "/sys/devices/.../usb1")
 * 
 * @return 0 on success, negative error code on failure
 * 
 * @note device_path must be a valid sysfs path starting with "/sys/"
 * @note Virtual devices may have limited information available
 */
int plugtop_read_device_info(
    const char* device_path
);

#ifdef __cplusplus
}
#endif

#endif /* PLUGTOP_H */