/*
g935rgb.c 
          
Standalone LED controller for Logitech G935 headset
Also compatible with G933 and similar Logitech headsets

Usage: g935rgb <zone> <mode> [color] [options]

Based on OpenRGB LogitechG933Controller implementation
GPL-2.0-or-later
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <hidapi/hidapi.h>

// OpenBSD compatibility - hidapi uses different function name
#ifdef __OpenBSD__
#define hid_init hidapi_hid_init
#endif

#define LOGITECH_VID            0x046D
#define LOGITECH_G935_PID       0x0A87
#define LOGITECH_G933_PID       0x0A5B
#define PACKET_SIZE             20
#define RETRY_COUNT             3
#define MODE_OFF                0x00
#define MODE_DIRECT             0x01
#define ZONE_LOGO               0x00
#define ZONE_STRIP              0x01

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
} rgb_color;

void print_usage(const char *progname) {
    printf("Logitech G935/G933 LED Controller\n\n");
    printf("Usage: %s <zone> <color|off>\n\n", progname);

    printf("Zones:\n");
    printf("  logo      - Logo LED\n");
    printf("  strip     - LED strip\n");
    printf("  both      - Both zones\n\n");

    printf("Color:\n");
    printf("  RRGGBB    - Hex RGB color\n");
    printf("  off       - Turn off LEDs\n\n");

    printf("Examples:\n");
    printf("  %s logo ff0000      # Red logo\n", progname);
    printf("  %s strip 00ff00     # Green strip\n", progname);
    printf("  %s both 0000ff      # Blue both zones\n", progname);
    printf("  %s both off         # Turn off all LEDs\n", progname);
    printf("  %s logo FF00FF      # Purple logo (uppercase works too)\n\n", progname);
}

int parse_color(const char *hex_str, rgb_color *color) {
    if (strlen(hex_str) != 6) {
        return -1;
    }

    unsigned int rgb;
    if (sscanf(hex_str, "%6x", &rgb) != 1) {
        return -1;
    }

    color->r = (rgb >> 16) & 0xFF;
    color->g = (rgb >> 8) & 0xFF;
    color->b = rgb & 0xFF;

    return 0;
}

int send_packet(hid_device *dev, unsigned char zone, unsigned char mode,
                rgb_color *color, int is_direct) {
    unsigned char packet[PACKET_SIZE];
    int retry;

    memset(packet, 0x00, PACKET_SIZE);

    packet[0] = 0x11;
    packet[1] = 0xFF;
    packet[2] = 0x04;
    packet[4] = zone;

    if (mode == MODE_OFF) {
        packet[3] = 0x3F;
    } else if (is_direct) {
        packet[3] = 0xCA;
    } else {
        packet[3] = 0x3A;
        packet[5] = mode;

        if (color) {
            packet[6] = color->r;
            packet[7] = color->g;
            packet[8] = color->b;
        }

        if (mode == MODE_DIRECT) {
            packet[9] = 0x02;
        }
    }

    for (retry = 0; retry < RETRY_COUNT; retry++) {
        unsigned char response[PACKET_SIZE];
        int ret;

        usleep(1000);
        ret = hid_write(dev, packet, PACKET_SIZE);

        if (ret == PACKET_SIZE) {
            usleep(1000);
            hid_read_timeout(dev, response, PACKET_SIZE, 20);
            return 0;
        }

        usleep(10000);
    }

    fprintf(stderr, "Error: Failed to send packet after %d retries\n", RETRY_COUNT);
    return -1;
}

int set_led_mode(hid_device *dev, unsigned char zone, unsigned char mode,
                 rgb_color *color) {
    if (mode == MODE_OFF) {
        return send_packet(dev, zone, MODE_OFF, NULL, 0);
    }

    if (mode == MODE_DIRECT) {
        if (send_packet(dev, zone, MODE_DIRECT, NULL, 1) != 0) {
            return -1;
        }
    }

    return send_packet(dev, zone, mode, color, 0);
}

int main(int argc, char **argv) {
    hid_device *dev = NULL;
    const char *zone_str, *value_str;
    unsigned char zones[2];
    int zone_count = 0;
    unsigned char mode;
    rgb_color color = {0, 0, 0};
    int i, ret = 0;

    if (argc != 3) {
        print_usage(argv[0]);
        return 1;
    }

    zone_str = argv[1];
    value_str = argv[2];

    if (strcasecmp(zone_str, "logo") == 0) {
        zones[0] = ZONE_LOGO;
        zone_count = 1;
    } else if (strcasecmp(zone_str, "strip") == 0) {
        zones[0] = ZONE_STRIP;
        zone_count = 1;
    } else if (strcasecmp(zone_str, "both") == 0) {
        zones[0] = ZONE_LOGO;
        zones[1] = ZONE_STRIP;
        zone_count = 2;
    } else {
        fprintf(stderr, "Error: Invalid zone '%s'\n", zone_str);
        fprintf(stderr, "Valid zones: logo, strip, both\n");
        print_usage(argv[0]);
        return 1;
    }

    if (strcasecmp(value_str, "off") == 0) {
        mode = MODE_OFF;
    } else {
        mode = MODE_DIRECT;
        if (parse_color(value_str, &color) != 0) {
            fprintf(stderr, "Error: Invalid value '%s'\n", value_str);
            fprintf(stderr, "Expected: 6-digit hex color (RRGGBB) or 'off'\n");
            return 1;
        }
    }

    if (hid_init() != 0) {
        fprintf(stderr, "Error: Failed to initialize hidapi\n");
        return 1;
    }

    dev = hid_open(LOGITECH_VID, LOGITECH_G935_PID, NULL);
    if (!dev) {
        dev = hid_open(LOGITECH_VID, LOGITECH_G933_PID, NULL);
    }

    if (!dev) {
        fprintf(stderr, "Error: Could not open Logitech headset\n");
        fprintf(stderr, "Make sure the device is connected and you have permissions.\n");
        hid_exit();
        return 1;
    }

    printf("Found Logitech headset\n");

    for (i = 0; i < zone_count; i++) {
        const char *zone_name = (zones[i] == ZONE_LOGO) ? "logo" : "strip";

        if (mode == MODE_OFF) {
            printf("Turning off %s...\n", zone_name);
        } else {
            printf("Setting %s to #%02X%02X%02X...\n",
                   zone_name, color.r, color.g, color.b);
        }

        if (set_led_mode(dev, zones[i], mode, &color) != 0) {
            fprintf(stderr, "Error: Failed to set %s\n", zone_name);
            ret = 1;
        }
    }

    if (ret == 0) {
        printf("Success!\n");
    }

    hid_close(dev);
    hid_exit();

    return ret;
}
