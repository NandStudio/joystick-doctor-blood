#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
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

// Leaves UTF-8 text in the clipboard.
uint32_t jd_copy_text(const uint8_t *text, size_t len) {
    if (len == 0 || len > 1 << 24) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)text, (int)len, NULL, 0);
    HGLOBAL block = n > 0 ? GlobalAlloc(GMEM_MOVEABLE, ((size_t)n + 1) * sizeof(wchar_t)) : NULL;
    wchar_t *wide = block ? GlobalLock(block) : NULL;
    if (!wide) { if (block) GlobalFree(block); return 0; }
    MultiByteToWideChar(CP_UTF8, 0, (const char *)text, (int)len, wide, n);
    wide[n] = 0;
    GlobalUnlock(block);
    if (!OpenClipboard(NULL)) { GlobalFree(block); return 0; }
    EmptyClipboard();
    // From here on the block belongs to Windows.
    BOOL kept = SetClipboardData(CF_UNICODETEXT, block) != NULL;
    CloseClipboard();
    if (!kept) GlobalFree(block);
    return kept;
}

// The version of Windows, as 10.0.26100. Returns the bytes written.
size_t jd_windows_version(uint8_t *out, size_t cap) {
    typedef LONG(WINAPI * Ask)(OSVERSIONINFOW *);
    OSVERSIONINFOW v = {.dwOSVersionInfoSize = sizeof v};
    // GetVersionEx answers what the program's manifest says, not what is running.
    Ask ask = (Ask)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
    if (!ask || ask(&v) != 0) return 0;
    int n = snprintf((char *)out, cap, "%lu.%lu.%lu", v.dwMajorVersion, v.dwMinorVersion, v.dwBuildNumber);
    return n > 0 && (size_t)n < cap ? (size_t)n : 0;
}

// Opens an https page in the browser.
uint32_t jd_browse(const uint8_t *url, size_t len) {
    wchar_t wide[512];
    int n = len && len < 512 ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)url, (int)len, wide, 511) : 0;
    wide[n] = 0;
    if (wcsncmp(wide, L"https://", 8) != 0) return 0;
    return (INT_PTR)ShellExecuteW(NULL, L"open", wide, NULL, NULL, SW_SHOWNORMAL) > 32;
}
