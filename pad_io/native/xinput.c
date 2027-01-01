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
