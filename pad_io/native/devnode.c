#include <stdint.h>
#include <windows.h>
#include <devpropdef.h>
#include <cfgmgr32.h>

static DEVINST find(const uint8_t *name, size_t len) {
    wchar_t wide[MAX_DEVICE_ID_LEN + 1];
    DEVINST node = 0;
    int n = len && len < MAX_DEVICE_ID_LEN ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)name, (int)len, wide, MAX_DEVICE_ID_LEN) : 0;
    if (n == 0) return 0;
    wide[n] = 0;
    return CM_Locate_DevNodeW(&node, wide, CM_LOCATE_DEVNODE_NORMAL) == CR_SUCCESS ? node : 0;
}

static size_t text(const wchar_t *wide, uint8_t *out, size_t cap) {
    int n = WideCharToMultiByte(CP_UTF8, 0, wide, -1, (char *)out, (int)cap, NULL, NULL);
    return n > 0 ? (size_t)n - 1 : 0;
}

// The name of the device that a device hangs from. Returns the bytes written, 0 at the top.
size_t jd_node_parent(const uint8_t *name, size_t len, uint8_t *out, size_t cap) {
    wchar_t wide[MAX_DEVICE_ID_LEN + 1];
    DEVINST up = 0, node = find(name, len);
    if (node == 0 || CM_Get_Parent(&up, node, 0) != CR_SUCCESS) return 0;
    if (CM_Get_Device_IDW(up, wide, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) return 0;
    return text(wide, out, cap);
}

// What a device calls itself on its bus.
size_t jd_node_label(const uint8_t *name, size_t len, uint8_t *out, size_t cap) {
    static const DEVPROPKEY key = {{0x540B947E, 0x8B40, 0x45BC, {0xA8, 0xA2, 0x6A, 0x0B, 0x89, 0x4C, 0xBD, 0xA2}}, 4};
    wchar_t wide[256];
    ULONG size = sizeof wide;
    DEVPROPTYPE type = 0;
    DEVINST node = find(name, len);
    if (node == 0 || CM_Get_DevNode_PropertyW(node, &key, &type, (PBYTE)wide, &size, 0) != CR_SUCCESS || type != DEVPROP_TYPE_STRING) return 0;
    return text(wide, out, cap);
}

// The mode of DsHidMini for a device, from 1 to 7, or 0 when it does not use that driver.
uint32_t jd_node_mode(const uint8_t *name, size_t len) {
    static const DEVPROPKEY key = {{0x6D293077, 0xC3D6, 0x4062, {0x95, 0x97, 0xBE, 0x43, 0x89, 0x40, 0x4C, 0x02}}, 2};
    BYTE mode = 0;
    ULONG size = sizeof mode;
    DEVPROPTYPE type = 0;
    DEVINST node = find(name, len);
    if (node == 0 || CM_Get_DevNode_PropertyW(node, &key, &type, &mode, &size, 0) != CR_SUCCESS) return 0;
    return mode <= 7 ? mode : 0;
}
