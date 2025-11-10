#include "plugtop.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) 
{
    printf("=== Plugtop Demo ===\n\n");

    // Demo 1: Find all USB devices
    printf("1. Finding all USB devices:\n");
    printf("----------------------------\n");
    plugtop_find_devices("usb");
    printf("\n");

    // Demo 2: Query specific device (if path provided)
    if (argc > 1) {
        printf("2. Querying device: %s\n", argv[1]);
        printf("----------------------------\n");
        int r = plugtop_read_device_info(argv[1]);
        if (r < 0) {
            fprintf(stderr, "Failed to read device info\n");
        }
        printf("\n");
    } else {
        printf("2. Query device example:\n");
        printf("   Usage: %s /sys/devices/.../usb1/1-1\n\n", argv[0]);
    }

    // Demo 3: Listen for USB events (commented out by default)
    printf("3. To monitor USB events in real-time, uncomment the line below:\n");
    printf("   // plugtop_listen_devices(\"usb\");\n\n");
    
    // Uncomment to enable event monitoring:
    // plugtop_listen_devices("usb");

    printf("Demo finished.\n");
    return 0;
}