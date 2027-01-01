#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <windows.h>
#include <hidapi.h>
#include <hidapi_winapi.h>

static size_t put(uint8_t *out, size_t cap, size_t at, const char *text) {
    for (; *text; text++, at++) if (at < cap) out[at] = (uint8_t)*text;
    return at;
}

// One line per joystick or gamepad: vendor, product, path and name, with tabs between them.
// Returns the size of the whole text, which may be more than `cap`.
size_t jd_hid_list(uint8_t *out, size_t cap) {
    size_t at = 0;
    struct hid_device_info *all = hid_enumerate(0, 0);
    for (struct hid_device_info *d = all; d; d = d->next) {
        if (d->usage_page != 1 || (d->usage != 4 && d->usage != 5)) continue;
        char id[16], name[256] = "";
        snprintf(id, sizeof id, "%u\t%u\t", d->vendor_id, d->product_id);
        if (d->product_string) WideCharToMultiByte(CP_UTF8, 0, d->product_string, -1, name, sizeof name - 1, NULL, NULL);
        for (char *c = name; *c; c++) if ((unsigned char)*c < ' ') *c = ' ';
        at = put(out, cap, at, id);
        at = put(out, cap, at, d->path);
        at = put(out, cap, at, "\t");
        at = put(out, cap, at, name);
        at = put(out, cap, at, "\n");
    }
    hid_free_enumeration(all);
    return at;
}

hid_device *jd_hid_open(const uint8_t *path, size_t len) {
    char text[1024];
    if (len == 0 || len >= sizeof text) return NULL;
    memcpy(text, path, len);
    text[len] = 0;
    hid_device *dev = hid_open_path(text);
    // A pad that stops listening must not hold the readings for a whole second.
    if (dev) { hid_set_nonblocking(dev, 1); hid_winapi_set_write_timeout(dev, 200); }
    return dev;
}

int32_t jd_hid_read(hid_device *dev, uint8_t *out, size_t cap, int32_t wait_ms) { return hid_read_timeout(dev, out, cap, wait_ms); }

int32_t jd_hid_write(hid_device *dev, const uint8_t *data, size_t len) { return hid_write(dev, data, len); }

// Asks for feature report `data[0]` and leaves the answer in `data`.
int32_t jd_hid_feature(hid_device *dev, uint8_t *data, size_t cap) { return hid_get_feature_report(dev, data, cap); }

void jd_hid_close(hid_device *dev) { hid_close(dev); }
