#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <softpub.h>
#include <wintrust.h>

typedef struct { HANDLE file, process; wchar_t path[MAX_PATH + 1]; } Held;

static int wide(const uint8_t *text, size_t len, wchar_t *out, int cap) {
    int n = len && len < (size_t)cap ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text, (int)len, out, cap - 1) : 0;
    out[n] = 0;
    return n;
}

// Opens a program so that nobody can change or replace it until it is let go.
Held *jd_held_open(const uint8_t *path, size_t len) {
    Held *h = calloc(1, sizeof *h);
    if (h && wide(path, len, h->path, MAX_PATH + 1)) {
        h->file = CreateFileW(h->path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (h->file != INVALID_HANDLE_VALUE) return h;
    }
    free(h);
    return NULL;
}

void jd_held_close(Held *h) {
    if (h->process) CloseHandle(h->process);
    CloseHandle(h->file);
    free(h);
}

// Who signed the program, when Windows trusts the signature. Returns the bytes written, 0 when it does not.
size_t jd_held_signer(Held *h, uint8_t *out, size_t cap) {
    WINTRUST_FILE_INFO file = {.cbStruct = sizeof file, .pcwszFilePath = h->path, .hFile = h->file};
    WINTRUST_DATA data = {
        .cbStruct = sizeof data, .dwUIChoice = WTD_UI_NONE, .fdwRevocationChecks = WTD_REVOKE_WHOLECHAIN, .dwUnionChoice = WTD_CHOICE_FILE,
        .pFile = &file, .dwStateAction = WTD_STATEACTION_VERIFY, .dwProvFlags = WTD_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT,
    };
    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    size_t size = 0;
    if (WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &data) == ERROR_SUCCESS) {
        CRYPT_PROVIDER_DATA *all = WTHelperProvDataFromStateData(data.hWVTStateData);
        CRYPT_PROVIDER_SGNR *signer = all ? WTHelperGetProvSignerFromChain(all, 0, FALSE, 0) : NULL;
        CRYPT_PROVIDER_CERT *cert = signer ? WTHelperGetProvCertFromChain(signer, 0) : NULL;
        wchar_t name[256];
        // The name in the certificate itself, never the one the file gives.
        if (cert && CertGetNameStringW(cert->pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, NULL, name, 256) > 1) {
            int n = WideCharToMultiByte(CP_UTF8, 0, name, -1, (char *)out, (int)cap, NULL, NULL);
            size = n > 0 ? (size_t)n - 1 : 0;
        }
    }
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &data);
    return size;
}

// Reads the next bytes of the program. Less than 0 when it fails.
int32_t jd_held_read(Held *h, uint8_t *out, size_t cap) {
    DWORD n = 0;
    return ReadFile(h->file, out, (DWORD)cap, &n, NULL) ? (int32_t)n : -1;
}

// Starts it as administrator, after Windows asks. Returns 0, 1 when the user says no, or 2 when it fails.
uint32_t jd_held_start(Held *h, const uint8_t *args, size_t len) {
    wchar_t tail[512], line[MAX_PATH + 32], msiexec[MAX_PATH + 16];
    const wchar_t *dot = wcsrchr(h->path, L'.');
    SHELLEXECUTEINFOW run = {.cbSize = sizeof run, .fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI, .lpVerb = L"runas", .nShow = SW_SHOWNORMAL};
    wide(args, len, tail, 512);
    run.lpFile = h->path;
    run.lpParameters = tail;
    if (dot && lstrcmpiW(dot, L".msi") == 0) {
        UINT n = GetSystemDirectoryW(msiexec, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) return 2;
        lstrcpyW(msiexec + n, L"\\msiexec.exe");
        lstrcpyW(line, L"/i \"");
        lstrcatW(line, h->path);
        lstrcatW(line, L"\"");
        run.lpFile = msiexec;
        run.lpParameters = line;
    }
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    BOOL started = ShellExecuteExW(&run);
    DWORD why = GetLastError();
    CoUninitialize();
    if (!started) return why == ERROR_CANCELLED ? 1 : 2;
    h->process = run.hProcess;
    return 0;
}

// Returns 1 and the code it ended with once the started program is over.
uint32_t jd_held_ended(Held *h, uint32_t *code) {
    DWORD got = 0;
    if (h->process && WaitForSingleObject(h->process, 0) == WAIT_TIMEOUT) return 0;
    if (h->process) GetExitCodeProcess(h->process, &got);
    *code = got;
    return 1;
}
