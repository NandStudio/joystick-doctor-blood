#include <windows.h>
#include <xinput.h>

typedef DWORD(WINAPI *get_state_fn)(DWORD, XINPUT_STATE *);

static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static get_state_fn get_state;

static BOOL CALLBACK load(PINIT_ONCE o, PVOID p, PVOID *c) {
    (void)o; (void)p; (void)c;
    const wchar_t *names[] = {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"};
    for (int i = 0; i < 3 && !get_state; i++) {
        HMODULE dll = LoadLibraryExW(names[i], NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) continue;
        // Ordinal 100 is the undocumented call that also reports the guide button.
        get_state = (get_state_fn)(void *)GetProcAddress(dll, MAKEINTRESOURCEA(100));
        if (!get_state) get_state = (get_state_fn)(void *)GetProcAddress(dll, "XInputGetState");
    }
    return TRUE;
}

unsigned jd_xinput_state(unsigned slot, XINPUT_STATE *out) {
    InitOnceExecuteOnce(&once, load, NULL, NULL);
    return get_state ? get_state(slot, out) : ERROR_DEVICE_NOT_CONNECTED;
}

typedef struct {
    XINPUT_CAPABILITIES caps;
    WORD vendor, product, version, unused;
    DWORD unused2;
} caps_ex;

// Vendor in the high half, product in the low half, 0 when Windows does not say.
unsigned jd_xinput_id(unsigned slot) {
    typedef DWORD(WINAPI *caps_fn)(DWORD, DWORD, DWORD, caps_ex *);
    HMODULE dll = LoadLibraryExW(L"xinput1_4.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    // Ordinal 108 is the undocumented call that also reports the USB identifiers.
    caps_fn get = dll ? (caps_fn)(void *)GetProcAddress(dll, MAKEINTRESOURCEA(108)) : NULL;
    caps_ex c = {0};
    unsigned id = get && get(1, slot, 0, &c) == ERROR_SUCCESS ? (unsigned)c.vendor << 16 | c.product : 0;
    if (dll) FreeLibrary(dll);
    return id;
}
