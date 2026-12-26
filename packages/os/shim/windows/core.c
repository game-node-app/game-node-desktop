/* Windows shim: Win32 calls that portable Blood and `std` cannot make. */
#include "gnos.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <shellapi.h>
#include <shlobj.h>

/* Copies `len` bytes of `text` into `out` as UTF-8 with a NUL, refusing NUL-containing or
 * oversized input so a caller never silently loses bytes. */
static int copy_text(const uint8_t *text, size_t len, char out[GNOS_PATH_MAX]) {
    if (len == 0 || len >= GNOS_PATH_MAX) {
        return GNOS_ERR_FAILED;
    }
    if (memchr(text, 0, len) != NULL) {
        return GNOS_ERR_FAILED;
    }
    memcpy(out, text, len);
    out[len] = 0;
    return GNOS_OK;
}

/* UTF-8 to a UTF-16 buffer the caller frees with LocalFree (ShellExecuteW wants wide text). */
static wchar_t *wide_from_utf8(const uint8_t *text, size_t len) {
    char narrow[GNOS_PATH_MAX];
    if (copy_text(text, len, narrow) != GNOS_OK) {
        return NULL;
    }
    int need = MultiByteToWideChar(CP_UTF8, 0, narrow, -1, NULL, 0);
    if (need <= 0) {
        return NULL;
    }
    wchar_t *wide = (wchar_t *)LocalAlloc(LMEM_FIXED, (SIZE_T)need * sizeof(wchar_t));
    if (wide == NULL) {
        return NULL;
    }
    if (MultiByteToWideChar(CP_UTF8, 0, narrow, -1, wide, need) != need) {
        LocalFree(wide);
        return NULL;
    }
    return wide;
}

int32_t gnos_abi_version(void) { return 1; }

/* Hands `target` to the shell. The URI or path is one argument of ShellExecuteW, never a shell
 * command line, so nothing is reparsed. */
int32_t gnos_open(const uint8_t *target, size_t len, int32_t wait) {
    (void)wait;
    wchar_t *wide = wide_from_utf8(target, len);
    if (wide == NULL) {
        return GNOS_ERR_FAILED;
    }
    HINSTANCE result = ShellExecuteW(NULL, L"open", wide, NULL, NULL, SW_SHOWNORMAL);
    LocalFree(wide);
    INT_PTR code = (INT_PTR)result;
    if (code > 32) {
        return GNOS_OK;
    }
    /* ERROR_NO_ASSOCIATION: no handler is registered for the scheme. */
    if (code == SE_ERR_NOASSOC || code == ERROR_NO_ASSOCIATION) {
        return GNOS_ERR_NO_HANDLER;
    }
    if (code == SE_ERR_FNF || code == SE_ERR_PNF) {
        return GNOS_ERR_NOT_FOUND;
    }
    return GNOS_ERR_FAILED;
}

int32_t gnos_open_with(const uint8_t *program, size_t program_len, const uint8_t *target, size_t len, int32_t wait) {
    (void)program;
    (void)program_len;
    (void)target;
    (void)len;
    (void)wait;
    return GNOS_ERR_UNSUPPORTED;
}

int32_t gnos_chmod(const uint8_t *path, size_t len, uint32_t mode) {
    (void)path;
    (void)len;
    (void)mode;
    /* Windows files carry an ACL, not mode bits: there is no equivalent to tighten. */
    return GNOS_ERR_UNSUPPORTED;
}

/* Only an AppImage needs these two. */
void gnos_extract_images(void) {}

void gnos_unset(const uint8_t *name, size_t len) {
    (void)name;
    (void)len;
}

uint64_t gnos_uid(void) { return 0; }

uint32_t gnos_fixed_drives(void) {
    DWORD all = GetLogicalDrives(), fixed = 0;
    for (int n = 0; n < 26; n++) {
        wchar_t root[4] = {(wchar_t)(L'A' + n), L':', L'\\', 0};
        if ((all >> n & 1) && GetDriveTypeW(root) == DRIVE_FIXED) fixed |= 1u << n;
    }
    return fixed;
}

uint64_t gnos_free_space(const uint8_t *path, size_t len) {
    wchar_t *wide = wide_from_utf8(path, len);
    if (wide == NULL) {
        return 0;
    }
    ULARGE_INTEGER available;
    available.QuadPart = 0;
    BOOL ok = GetDiskFreeSpaceExW(wide, &available, NULL, NULL);
    LocalFree(wide);
    return ok ? (uint64_t)available.QuadPart : 0;
}

int32_t gnos_capacity_and_free(const uint8_t *path, size_t len, uint64_t *total,
                               uint64_t *free_bytes) {
    wchar_t *wide = wide_from_utf8(path, len);
    if (wide == NULL) {
        return GNOS_ERR_FAILED;
    }
    ULARGE_INTEGER available;
    ULARGE_INTEGER capacity;
    available.QuadPart = 0;
    capacity.QuadPart = 0;
    BOOL ok = GetDiskFreeSpaceExW(wide, &available, &capacity, NULL);
    LocalFree(wide);
    if (!ok) {
        return GNOS_ERR_FAILED;
    }
    *total = (uint64_t)capacity.QuadPart;
    *free_bytes = (uint64_t)available.QuadPart;
    return GNOS_OK;
}

/* The processor architecture as PROCESSOR_ARCHITECTURE reports it, in lowercase x86_64/arm64
 * spelling so both platforms name the same thing. */
uint64_t gnos_arch(uint8_t *out, size_t cap) {
    SYSTEM_INFO info;
    GetNativeSystemInfo(&info);
    const char *name = "unknown";
    switch (info.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64:
            name = "x86_64";
            break;
        case PROCESSOR_ARCHITECTURE_ARM64:
            name = "arm64";
            break;
        case PROCESSOR_ARCHITECTURE_INTEL:
            name = "x86";
            break;
        case PROCESSOR_ARCHITECTURE_ARM:
            name = "arm";
            break;
        default:
            break;
    }
    size_t len = strlen(name);
    if (len > cap) {
        return 0;
    }
    memcpy(out, name, len);
    return (uint64_t)len;
}

/* Reads at most `cap` bytes of `path` with links refused, as CreateFileW's
 * FILE_FLAG_OPEN_REPARSE_POINT reports a link rather than following it. */
int64_t gnos_read_bounded(const uint8_t *path, size_t len, uint8_t *out, size_t cap) {
    if (cap > GNOS_METADATA_LIMIT) {
        return -1;
    }
    wchar_t *wide = wide_from_utf8(path, len);
    if (wide == NULL) {
        return -1;
    }
    HANDLE handle = CreateFileW(wide, GENERIC_READ,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    LocalFree(wide);
    if (handle == INVALID_HANDLE_VALUE) {
        return -1;
    }
    BY_HANDLE_FILE_INFORMATION info;
    if (!GetFileInformationByHandle(handle, &info) ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        CloseHandle(handle);
        return -1;
    }
    DWORD done = 0;
    DWORD want = (DWORD)cap;
    if (!ReadFile(handle, out, want, &done, NULL)) {
        CloseHandle(handle);
        return -1;
    }
    CloseHandle(handle);
    return (int64_t)done;
}
