#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

// Local time as 2027-01-31T18:05:09. Returns its length, and copies it into `out` when it fits.
size_t jd_local_time(uint8_t *out, size_t cap) {
    SYSTEMTIME t;
    char text[32];
    GetLocalTime(&t);
    int n = snprintf(text, sizeof text, "%04u-%02u-%02uT%02u:%02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    if (n > 0 && (size_t)n <= cap) memcpy(out, text, n);
    return n > 0 ? n : 0;
}
