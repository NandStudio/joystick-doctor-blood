#include <stdint.h>
#include <windows.h>
#include <shellapi.h>

// Any of these files or folders means that the driver is there.
static const wchar_t *const MARKS[][4] = {
    {L"%SystemRoot%\\System32\\drivers\\ViGEmBus.sys"},
    {L"%SystemRoot%\\System32\\drivers\\HidHide.sys"},
    {L"%SystemRoot%\\System32\\drivers\\dshidmini.sys", L"%SystemRoot%\\System32\\drivers\\UMDF\\dshidmini.dll",
     L"%ProgramFiles%\\Nefarius Software Solutions\\DsHidMini", L"%ProgramFiles%\\DsHidMini"},
    {L"%SystemRoot%\\System32\\drivers\\ScpVBus.sys", L"%ProgramFiles%\\ScpToolkit", L"%ProgramFiles%\\Nefarius Software Solutions\\ScpToolkit"},
};
static const wchar_t *const PAGES[] = {
    L"https://github.com/nefarius/ViGEmBus/releases/latest",
    L"https://github.com/nefarius/HidHide/releases/latest",
    L"https://github.com/nefarius/DsHidMini/releases/latest",
};

uint32_t jd_driver_present(uint32_t which) {
    wchar_t path[MAX_PATH + 1];
    if (which > 3) return 0;
    for (int i = 0; i < 4 && MARKS[which][i]; i++) {
        DWORD n = ExpandEnvironmentStringsW(MARKS[which][i], path, MAX_PATH);
        if (n && n <= MAX_PATH && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) return 1;
    }
    return 0;
}

uint32_t jd_driver_page(uint32_t which) {
    if (which > 2) return 0;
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
