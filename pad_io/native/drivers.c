#include <stdint.h>
#include <windows.h>
#include <shellapi.h>

static const wchar_t *const FILES[] = {L"\\drivers\\ViGEmBus.sys", L"\\drivers\\HidHide.sys"};
static const wchar_t *const PAGES[] = {
    L"https://github.com/nefarius/ViGEmBus/releases/latest",
    L"https://github.com/nefarius/HidHide/releases/latest",
};

uint32_t jd_driver_present(uint32_t which) {
    wchar_t path[MAX_PATH + 32];
    if (which > 1) return 0;
    UINT n = GetSystemDirectoryW(path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return 0;
    lstrcpyW(path + n, FILES[which]);
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

uint32_t jd_driver_page(uint32_t which) {
    if (which > 1) return 0;
    return (INT_PTR)ShellExecuteW(NULL, L"open", PAGES[which], NULL, NULL, SW_SHOWNORMAL) > 32;
}

// Shows a folder in the Explorer. `path` is UTF-8 without an end mark.
uint32_t jd_open_folder(const uint8_t *path, size_t len) {
    wchar_t wide[MAX_PATH + 1];
    int n = len && len < MAX_PATH ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, (int)len, wide, MAX_PATH) : 0;
    if (n == 0) return 0;
    wide[n] = 0;
    DWORD kind = GetFileAttributesW(wide);
    if (kind == INVALID_FILE_ATTRIBUTES || !(kind & FILE_ATTRIBUTE_DIRECTORY)) return 0;
    return (INT_PTR)ShellExecuteW(NULL, L"explore", wide, NULL, NULL, SW_SHOWNORMAL) > 32;
}
