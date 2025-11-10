#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <systemd/sd-device.h>

#include "plugtop.h"

/* ====================================================== */
/* =================== Helper Functions ================= */
/* ====================================================== */

/**
 * Print information about a USB device.
 */
static void print_device_info(const char *action_str, sd_device *usb_dev, const char *syspath)
{
    const char *vid = NULL, *pid = NULL, *serial = NULL, *devclass = NULL;
    const char *vendor = NULL, *product = NULL;
    
    if (usb_dev) {
        (void) sd_device_get_property_value(usb_dev, "ID_VENDOR_ID",    &vid);
        (void) sd_device_get_property_value(usb_dev, "ID_MODEL_ID",     &pid);
        (void) sd_device_get_property_value(usb_dev, "ID_SERIAL_SHORT", &serial);
        (void) sd_device_get_sysattr_value(usb_dev, "bDeviceClass",     &devclass);
        (void) sd_device_get_property_value(usb_dev, "ID_VENDOR_FROM_DATABASE", &vendor);
        (void) sd_device_get_property_value(usb_dev, "ID_MODEL_FROM_DATABASE",  &product);
    }

    printf("\n┌─ Device Event ─────────────────────────────────────\n");
    printf("│ Action:  [%s]\n", action_str);
    
    if (vid && pid) {
        printf("│ Device:  %s:%s", vid, pid);
        if (vendor || product) {
            printf(" (%s %s)", vendor ?: "Unknown", product ?: "");
        }
        printf("\n");
    }
    
    if (devclass) {
        const char *class_name = "Unknown";
        if (strcmp(devclass, "00") == 0) class_name = "Device";
        else if (strcmp(devclass, "01") == 0) class_name = "Audio";
        else if (strcmp(devclass, "02") == 0) class_name = "Communication";
        else if (strcmp(devclass, "03") == 0) class_name = "HID";
        else if (strcmp(devclass, "05") == 0) class_name = "Physical";
        else if (strcmp(devclass, "06") == 0) class_name = "Image";
        else if (strcmp(devclass, "07") == 0) class_name = "Printer";
        else if (strcmp(devclass, "08") == 0) class_name = "Mass Storage";
        else if (strcmp(devclass, "09") == 0) class_name = "Hub";
        else if (strcmp(devclass, "0a") == 0) class_name = "CDC-Data";
        else if (strcmp(devclass, "0b") == 0) class_name = "Smart Card";
        else if (strcmp(devclass, "0e") == 0) class_name = "Video";
        else if (strcmp(devclass, "ef") == 0) class_name = "Misc";
        else if (strcmp(devclass, "ff") == 0) class_name = "Vendor Specific";
        
        printf("│ Class:   0x%s (%s)\n", devclass, class_name);
    }
    
    if (serial) {
        printf("│ Serial:  %s\n", serial);
    }
    
    if (syspath) {
        // Just show last 50 characters if too long
        const char *short_path = syspath;
        size_t len = strlen(syspath);
        if (len > 50) {
            short_path = syspath + len - 50;
            printf("│ Path:    ...%s\n", short_path);
        } else {
            printf("│ Path:    %s\n", syspath);
        }
    }
    
    printf("└────────────────────────────────────────────────────────\n");
}

/**
 * Handle device events from the monitor.
 */
static int device_handler(sd_device_monitor *m, sd_device *dev, void *userdata) 
{
    (void)m; (void)userdata;

    const char *action_str = "unknown";
    sd_device_action_t action;
    if (sd_device_get_action(dev, &action) >= 0) {
        switch (action) {
            case SD_DEVICE_ADD:    action_str = "add";    break;
            case SD_DEVICE_REMOVE: action_str = "remove"; break;
            case SD_DEVICE_CHANGE: action_str = "change"; break;
            default:               action_str = "other";  break;
        }
    }

    const char *syspath = NULL;
    int r = sd_device_get_syspath(dev, &syspath);
    if (r < 0) {
        fprintf(stderr, "Failed to get syspath: %s\n", strerror(-r));
        return r;
    }

    sd_device *usb_dev = NULL;
    (void) sd_device_get_parent_with_subsystem_devtype(dev, "usb", "usb_device", &usb_dev);

    print_device_info(action_str, usb_dev, syspath);
    sd_device_unref(usb_dev);

    return 0;
}

/**
 * Cleanup function to unref enumerator and monitor.
 */
void plugt_exit(sd_device_enumerator **enumerator, sd_device_monitor **monitor) 
{
    if (enumerator) sd_device_enumerator_unref(*enumerator);
    if (monitor) sd_device_monitor_unref(*monitor);
}

/**
 * List devices matching the given subsystem.
 */
static int plugt_list(sd_device_enumerator **enumerator, const char* subsystem) 
{
    if (!enumerator) return -1;

    int r;
    sd_device *dev;

    if (subsystem) {
        r = sd_device_enumerator_add_match_subsystem(*enumerator, subsystem, true);
        if (r < 0) {
            fprintf(stderr, "Failed to add subsystem match: %s\n", strerror(-r));
            sd_device_enumerator_unref(*enumerator);
            return r;
        }
    }

    for (dev = sd_device_enumerator_get_device_first(*enumerator);
        dev;
        dev = sd_device_enumerator_get_device_next(*enumerator)) {
        const char *syspath;

        if (sd_device_get_syspath(dev, &syspath) >= 0) {
            printf("Device found: %s\n", syspath);
        } else {
            fprintf(stderr, "Failed to get device syspath\n");
            return 1;
        }
    }

    return 0;
}

/**
 * Setup monitor filter for the given subsystem.
 */
static int setup_monitor_filter(sd_device_monitor *monitor, const char *subsystem)
{
    if (!monitor || !subsystem) return -1;
    
    int r = sd_device_monitor_filter_add_match_subsystem_devtype(monitor, subsystem, NULL);
    if (r < 0) {
        fprintf(stderr, "Failed to add subsystem match: %s\n", strerror(-r));
    }
    return r;
}

/**
 * Setup event loop and start monitoring.
 */
static int setup_event_loop(sd_device_monitor *monitor, sd_event **event)
{
    if (!monitor || !event) return -1;

    int r = sd_event_new(event);
    if (r < 0) {
        fprintf(stderr, "Failed to create event loop: %s\n", strerror(-r));
        return r;
    }

    r = sd_device_monitor_attach_event(monitor, *event);
    if (r < 0) {
        fprintf(stderr, "Failed to attach monitor to event: %s\n", strerror(-r));
        sd_event_unref(*event);
        *event = NULL;
        return r;
    }

    r = sd_device_monitor_start(monitor, device_handler, NULL);
    if (r < 0) {
        fprintf(stderr, "Failed to start monitor: %s\n", strerror(-r));
        sd_event_unref(*event);
        *event = NULL;
        return r;
    }

    return 0;
}

/**
 * Listen for device events matching the given subsystem.
 */
int plugt_listen(sd_device_monitor **monitor, const char* subsystem)
{
    if (!monitor) {
        return -1;
    }

    sd_event *event = NULL;
    int r;

    if (subsystem) {
        r = setup_monitor_filter(*monitor, subsystem);
        if (r < 0) {
            return r;
        }
    }

    r = setup_event_loop(*monitor, &event);
    if (r < 0) {
        return r;
    }

    printf("Monitoring %s devices (Ctrl+C to quit)...\n", 
           subsystem ? subsystem : "all");

    r = sd_event_loop(event);
    if (r < 0) {
        fprintf(stderr, "Event loop failed: %s\n", strerror(-r));
    }

    sd_event_unref(event);
    return r;
}

/**
 * Load device from syspath and extract device info.
 */
static int load_and_print_device(const char *device_path, const char *action_str)
{
    sd_device *dev = NULL;
    int r;

    r = sd_device_new_from_syspath(&dev, device_path);
    if (r < 0) {
        fprintf(stderr, "Failed to create device from path '%s': %s\n", 
                device_path, strerror(-r));
        return r;
    }

    const char *syspath = NULL;
    r = sd_device_get_syspath(dev, &syspath);
    if (r < 0) {
        fprintf(stderr, "Failed to get syspath: %s\n", strerror(-r));
        sd_device_unref(dev);
        return r;
    }

    sd_device *usb_dev = NULL;
    /* Ignore failure */
    (void)sd_device_get_parent_with_subsystem_devtype(dev, "usb", "usb_device", &usb_dev);

    print_device_info(action_str, usb_dev, syspath);
    sd_device_unref(dev);
    return 0;
}

/* ====================================================== */
/* ===================== Public API ===================== */
/* ====================================================== */

int plugtop_find_devices(const char* subsystem) 
{
    sd_device_enumerator *enumerator;
    int r = sd_device_enumerator_new(&enumerator);
    if (r < 0) {
        fprintf(stderr, "Failed to create enumerator: %s\n", strerror(-r));
        return -1;
    }

    r = plugt_list(&enumerator, subsystem);
    if (r < 0) {
        fprintf(stderr, "Failed to list devices\n");
        return -1;
    }

    plugt_exit(&enumerator, NULL);
    return 0;
}

int plugtop_listen_devices(const char* subsystem)
{
    sd_device_monitor *monitor;
    int r = sd_device_monitor_new(&monitor);
    if (r < 0) {
        fprintf(stderr, "Failed to create monitor: %s\n", strerror(-r));
        return -1;
    }

    r = plugt_listen(&monitor, subsystem);
    if (r < 0) {
        fprintf(stderr, "Failed to listen for devices\n");
        return -1;
    }

    plugt_exit(NULL, &monitor);
    return 0;
}

int plugtop_read_device_info(const char* device_path) 
{
    if (!device_path) return -1;
    return load_and_print_device(device_path, "query");
}