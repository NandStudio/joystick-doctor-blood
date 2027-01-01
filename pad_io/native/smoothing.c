#include <windows.h>

// The window library reads this while it opens. A value set by the user wins.
void jd_smooth_in_gray(void) {
    if (GetEnvironmentVariableW(L"BLOOD_UI_CLEARTYPE", NULL, 0) == 0) SetEnvironmentVariableW(L"BLOOD_UI_CLEARTYPE", L"0");
}
