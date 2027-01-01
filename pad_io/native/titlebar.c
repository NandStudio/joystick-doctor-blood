#include <stdint.h>
#include <windows.h>
#include <dwmapi.h>

static BOOL CALLBACK own_window(HWND window, LPARAM found) {
    DWORD owner = 0;
    GetWindowThreadProcessId(window, &owner);
    if (owner != GetCurrentProcessId() || !IsWindowVisible(window) || GetWindow(window, GW_OWNER)) return TRUE;
    *(HWND *)found = window;
    return FALSE;
}

static COLORREF swapped(uint32_t rgb) { return RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255); }

// Gives the title bar the colours of the app. Returns 0 while there is no window or when this Windows cannot.
uint32_t jd_tint_titlebar(uint32_t back, uint32_t text, uint32_t dark) {
    HWND window = NULL;
    EnumWindows(own_window, (LPARAM)&window);
    if (!window) return 0;
    BOOL night = dark != 0;
    COLORREF b = swapped(back), t = swapped(text);
    // 20 is the dark mode of the buttons, 35 the background and 36 the text. The last two came with Windows 11.
    DwmSetWindowAttribute(window, 20, &night, sizeof night);
    return SUCCEEDED(DwmSetWindowAttribute(window, 35, &b, sizeof b)) && SUCCEEDED(DwmSetWindowAttribute(window, 36, &t, sizeof t));
}
