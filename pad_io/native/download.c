#include <stdint.h>
#include <stdlib.h>
#include <windows.h>
#include <winhttp.h>

typedef struct { HINTERNET session, site, request; } Download;

enum { BAD_ADDRESS = 1, NO_NETWORK = 2, NOT_TRUSTED = 3 };

void jd_get_close(Download *d) {
    if (d->request) WinHttpCloseHandle(d->request);
    if (d->site) WinHttpCloseHandle(d->site);
    if (d->session) WinHttpCloseHandle(d->session);
    free(d);
}

static uint32_t failure(void) {
    switch (GetLastError()) {
    case ERROR_WINHTTP_SECURE_FAILURE:
    case ERROR_WINHTTP_SECURE_CHANNEL_ERROR:
    case ERROR_WINHTTP_REDIRECT_FAILED: return NOT_TRUSTED;
    case ERROR_WINHTTP_INVALID_URL:
    case ERROR_WINHTTP_UNRECOGNIZED_SCHEME: return BAD_ADDRESS;
    default: return NO_NETWORK;
    }
}

static uint32_t start(Download *d, const wchar_t *url, DWORD chars) {
    wchar_t host[256], path[2048];
    URL_COMPONENTS parts = {.dwStructSize = sizeof parts, .lpszHostName = host, .dwHostNameLength = 256, .lpszUrlPath = path, .dwUrlPathLength = 2048};
    if (!WinHttpCrackUrl(url, chars, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) return BAD_ADDRESS;
    d->session = WinHttpOpen(L"joystick-doctor-blood", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0);
    if (!d->session) return NO_NETWORK;
    DWORD versions = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(d->session, WINHTTP_OPTION_SECURE_PROTOCOLS, &versions, sizeof versions)) {
        // Windows 10 has no TLS 1.3 here.
        versions = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
        if (!WinHttpSetOption(d->session, WINHTTP_OPTION_SECURE_PROTOCOLS, &versions, sizeof versions)) return NO_NETWORK;
    }
    WinHttpSetTimeouts(d->session, 10000, 10000, 10000, 20000);
    d->site = WinHttpConnect(d->session, host, parts.nPort, 0);
    d->request = d->site ? WinHttpOpenRequest(d->site, L"GET", path, NULL, NULL, NULL, WINHTTP_FLAG_SECURE) : NULL;
    if (!d->request) return NO_NETWORK;
    DWORD stay = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP, revoked = WINHTTP_ENABLE_SSL_REVOCATION;
    if (!WinHttpSetOption(d->request, WINHTTP_OPTION_REDIRECT_POLICY, &stay, sizeof stay)) return NO_NETWORK;
    if (!WinHttpSetOption(d->request, WINHTTP_OPTION_ENABLE_FEATURE, &revoked, sizeof revoked)) return NO_NETWORK;
    if (!WinHttpSendRequest(d->request, NULL, 0, NULL, 0, 0, 0) || !WinHttpReceiveResponse(d->request, NULL)) return failure();
    return 0;
}

// Asks for an https address. `status` gets 0 or why there is no answer.
Download *jd_get_open(const uint8_t *url, size_t len, uint32_t *status) {
    wchar_t wide[2048];
    int n = len && len < 2048 ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)url, (int)len, wide, 2048) : 0;
    Download *d = calloc(1, sizeof *d);
    *status = n == 0 || d == NULL ? BAD_ADDRESS : start(d, wide, (DWORD)n);
    if (*status == 0) return d;
    if (d) jd_get_close(d);
    return NULL;
}

// The HTTP status of the answer.
uint32_t jd_get_status(Download *d) {
    DWORD code = 0, size = sizeof code;
    WinHttpQueryHeaders(d->request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &code, &size, NULL);
    return code;
}

// The next bytes. 0 at the end and less than 0 when the connection breaks.
int32_t jd_get_read(Download *d, uint8_t *out, size_t cap) {
    DWORD n = 0;
    return WinHttpReadData(d->request, out, (DWORD)cap, &n) ? (int32_t)n : -1;
}
