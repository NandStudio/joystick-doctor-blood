#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <devpropdef.h>
#include <cfgmgr32.h>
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

// Sends feature report `data[0]`.
int32_t jd_hid_order(hid_device *dev, const uint8_t *data, size_t len) { return hid_send_feature_report(dev, data, len); }

// What the device says its reports look like. Returns the bytes written, or less than zero.
int32_t jd_hid_descriptor(hid_device *dev, uint8_t *out, size_t cap) { return hid_get_report_descriptor(dev, out, cap); }

void jd_hid_close(hid_device *dev) { hid_close(dev); }

// A number that changes when a HID device arrives or leaves. Far cheaper than listing them.
uint32_t jd_hid_stamp(void) {
    static const GUID hid = {0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};
    ULONG size = 0;
    if (CM_Get_Device_Interface_List_SizeW(&size, (GUID *)&hid, NULL, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS) return 0;
    wchar_t *list = malloc(size * sizeof *list);
    uint32_t sum = 2166136261u;
    if (list && CM_Get_Device_Interface_ListW((GUID *)&hid, NULL, list, size, CM_GET_DEVICE_INTERFACE_LIST_PRESENT) == CR_SUCCESS)
        for (ULONG i = 0; i < size; i++) sum = (sum ^ list[i]) * 16777619u;
    free(list);
    return sum;
}

// The name HidHide knows a device by, from its path. Both are UTF-8; returns the bytes written.
size_t jd_hid_instance(const uint8_t *path, size_t len, uint8_t *out, size_t cap) {
    static const DEVPROPKEY id = {{0x78C34FC8, 0x104A, 0x4ACA, {0x9E, 0xA4, 0x52, 0x4D, 0x52, 0x99, 0x6E, 0x57}}, 256};
    wchar_t wide[512], name[MAX_DEVICE_ID_LEN + 1];
    int n = len && len < 511 ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, (int)len, wide, 511) : 0;
    if (n == 0) return 0;
    wide[n] = 0;
    ULONG size = sizeof name;
    DEVPROPTYPE type = 0;
    if (CM_Get_Device_Interface_PropertyW(wide, &id, &type, (PBYTE)name, &size, 0) != CR_SUCCESS || type != DEVPROP_TYPE_STRING) return 0;
    int wrote = WideCharToMultiByte(CP_UTF8, 0, name, -1, (char *)out, (int)cap, NULL, NULL);
    return wrote > 0 ? (size_t)wrote - 1 : 0;
}
