#include "gdk_compat.h"

GDK_API HANDLE __stdcall XcrdOpenPackageW(const wchar_t* path) {
    if (!path) return INVALID_HANDLE_VALUE;
    return CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
}

GDK_API int __stdcall XcrdReadChunk(HANDLE hFile, uint64_t offset, void* buffer, uint32_t bytesToRead, uint32_t* bytesRead) {
    if (hFile == INVALID_HANDLE_VALUE || !buffer) return 0;
    LARGE_INTEGER li;
    li.QuadPart = (LONGLONG)offset;
    if (!SetFilePointerEx(hFile, li, NULL, FILE_BEGIN)) return 0;
    DWORD read = 0;
    BOOL ok = ReadFile(hFile, buffer, bytesToRead, &read, NULL);
    if (bytesRead) *bytesRead = (uint32_t)read;
    return ok ? 1 : 0;
}

GDK_API void __stdcall XcrdClosePackage(HANDLE hFile) {
    if (hFile != INVALID_HANDLE_VALUE && hFile != NULL) CloseHandle(hFile);
}

GDK_API int __stdcall XcrdOpenMappedPackageW(const wchar_t* path, XcrdMappedPackage* outPkg) {
    if (!path || !outPkg) return 0;
    outPkg->hFile    = INVALID_HANDLE_VALUE;
    outPkg->hMapping = NULL;
    outPkg->fileSize = 0;
    outPkg->baseView = NULL;

    HANDLE hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return 0;

    LARGE_INTEGER sizeLi;
    if (!GetFileSizeEx(hFile, &sizeLi) || sizeLi.QuadPart <= 0) {
        CloseHandle(hFile);
        return 0;
    }

    HANDLE hMap = CreateFileMappingW(hFile, NULL, PAGE_READONLY, 0, 0, NULL);
    if (!hMap) {
        CloseHandle(hFile);
        return 0;
    }

    void* view = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 0);
    if (!view) {
        CloseHandle(hMap);
        CloseHandle(hFile);
        return 0;
    }

    outPkg->hFile    = hFile;
    outPkg->hMapping = hMap;
    outPkg->fileSize = (uint64_t)sizeLi.QuadPart;
    outPkg->baseView = view;
    return 1;
}

GDK_API const void* __stdcall XcrdGetZeroCopyPointer(XcrdMappedPackage* pkg, uint64_t offset, uint64_t size) {
    if (!pkg || !pkg->baseView) return NULL;
    if (offset + size > pkg->fileSize) return NULL;
    return (const uint8_t*)pkg->baseView + offset;
}

GDK_API void __stdcall XcrdCloseMappedPackage(XcrdMappedPackage* pkg) {
    if (!pkg) return;
    if (pkg->baseView) { UnmapViewOfFile(pkg->baseView); pkg->baseView = NULL; }
    if (pkg->hMapping) { CloseHandle(pkg->hMapping);     pkg->hMapping = NULL; }
    if (pkg->hFile != INVALID_HANDLE_VALUE && pkg->hFile != NULL) {
        CloseHandle(pkg->hFile);
        pkg->hFile = INVALID_HANDLE_VALUE;
    }
    pkg->fileSize = 0;
}
