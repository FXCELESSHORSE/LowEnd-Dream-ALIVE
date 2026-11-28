#include "gdk_compat.h"

static uint64_t g_committedBytes = 0;
static const uint64_t MAX_COMMIT_BUDGET = 11ULL * 1024ULL * 1024ULL * 1024ULL;

#define MAX_PHYS_BLOCKS 256
typedef struct PhysBlock {
    HANDLE    hSection;
    uintptr_t physView;
    size_t    size;
} PhysBlock;

static PhysBlock g_physBlocks[MAX_PHYS_BLOCKS];

static DWORD SanitizeProtect(uint32_t flProtect, uint32_t allocType) {
    if ((allocType & MEM_COMMIT) == 0) return PAGE_NOACCESS;
    if (flProtect == 0 || flProtect == PAGE_NOACCESS) return PAGE_READWRITE;
    return (DWORD)(flProtect & 0xFF);
}

GDK_API void* __stdcall XMemAllocTracked(size_t size, uint64_t attributes) {
    (void)attributes;
    if (size == 0) size = 16;
    if (g_committedBytes + size > MAX_COMMIT_BUDGET) return NULL;
    void* p = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (p) g_committedBytes += size;
    return p;
}

GDK_API void* __stdcall XMemFreeTracked(void* ptr, uint64_t attributes) {
    (void)attributes;
    if (ptr) VirtualFree(ptr, 0, MEM_RELEASE);
    return NULL;
}

GDK_API void* __stdcall XMemAlloc(size_t size, uint64_t attr) { return XMemAllocTracked(size, attr); }
GDK_API void* __stdcall XMemAllocDefault(size_t size, uint64_t attr) { return XMemAllocTracked(size, attr); }
GDK_API void  __stdcall XMemFree(void* ptr, uint64_t attr) { XMemFreeTracked(ptr, attr); }
GDK_API void  __stdcall XMemFreeDefault(void* ptr, uint64_t attr) { XMemFreeTracked(ptr, attr); }

GDK_API void* __stdcall XMemVirtualAlloc(void* lpAddress, size_t dwSize, uint32_t flAllocationType, uint32_t flProtect, uint64_t attributes) {
    (void)attributes;
    if (dwSize == 0) return NULL;
    DWORD cleanType = (DWORD)(flAllocationType & (MEM_COMMIT | MEM_RESERVE | MEM_RESET | MEM_TOP_DOWN));
    if (cleanType == 0) cleanType = MEM_COMMIT | MEM_RESERVE;
    if ((cleanType & MEM_COMMIT) && (g_committedBytes + dwSize > MAX_COMMIT_BUDGET)) return NULL;
    DWORD prot = SanitizeProtect(flProtect, cleanType);
    void* res = VirtualAlloc(lpAddress, dwSize, cleanType, prot);
    if (res && (cleanType & MEM_COMMIT)) g_committedBytes += dwSize;
    return res;
}

GDK_API int __stdcall XMemAllocatePhysicalPages(size_t sizeInBytes, size_t alignmentInBytes, uint32_t flags, uintptr_t* pPhysicalAddress) {
    (void)alignmentInBytes; (void)flags;
    if (sizeInBytes == 0) sizeInBytes = 65536;
    if (g_committedBytes + sizeInBytes > MAX_COMMIT_BUDGET) return 0;

    int slot = -1;
    for (int i = 0; i < MAX_PHYS_BLOCKS; i++) {
        if (g_physBlocks[i].hSection == NULL) { slot = i; break; }
    }
    if (slot < 0) return 0;

    DWORD hi = (DWORD)((uint64_t)sizeInBytes >> 32);
    DWORD lo = (DWORD)((uint64_t)sizeInBytes & 0xFFFFFFFFULL);
    HANDLE hSec = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, hi, lo, NULL);
    if (!hSec) return 0;

    void* view = MapViewOfFile(hSec, FILE_MAP_ALL_ACCESS, 0, 0, sizeInBytes);
    if (!view) { CloseHandle(hSec); return 0; }

    g_physBlocks[slot].hSection = hSec;
    g_physBlocks[slot].physView = (uintptr_t)view;
    g_physBlocks[slot].size     = sizeInBytes;
    g_committedBytes += sizeInBytes;

    if (pPhysicalAddress) *pPhysicalAddress = (uintptr_t)view;
    return 1;
}

GDK_API int __stdcall XMemFreePhysicalPages(uintptr_t physAddr, size_t sizeInBytes) {
    (void)sizeInBytes;
    for (int i = 0; i < MAX_PHYS_BLOCKS; i++) {
        if (g_physBlocks[i].physView == physAddr && g_physBlocks[i].hSection != NULL) {
            UnmapViewOfFile((void*)g_physBlocks[i].physView);
            CloseHandle(g_physBlocks[i].hSection);
            if (g_committedBytes >= g_physBlocks[i].size) g_committedBytes -= g_physBlocks[i].size;
            g_physBlocks[i].hSection = NULL;
            g_physBlocks[i].physView = 0;
            g_physBlocks[i].size     = 0;
            return 1;
        }
    }
    return 0;
}

GDK_API int __stdcall XMemMapPhysicalPages(void* virtAddr, size_t size, uint32_t flags, uintptr_t physAddr) {
    (void)flags;
    if (!virtAddr || size == 0) return 0;
    HANDLE hSec = NULL;
    size_t offset = 0;
    for (int i = 0; i < MAX_PHYS_BLOCKS; i++) {
        uintptr_t base = g_physBlocks[i].physView;
        size_t bSize   = g_physBlocks[i].size;
        if (g_physBlocks[i].hSection && physAddr >= base && (physAddr + size) <= (base + bSize)) {
            hSec   = g_physBlocks[i].hSection;
            offset = (size_t)(physAddr - base);
            break;
        }
    }
    if (!hSec) return 0;

    /* Libera a reserva placeholder no sub-intervalo para mapear a visao compartilhada no mesmo endereco */
    VirtualFree(virtAddr, 0, MEM_RELEASE);
    void* mapped = MapViewOfFileEx(hSec, FILE_MAP_ALL_ACCESS, (DWORD)((uint64_t)offset >> 32), (DWORD)(offset & 0xFFFFFFFFULL), size, virtAddr);
    return (mapped == virtAddr) ? 1 : 0;
}

GDK_API int __stdcall XMemMapPhysicalPagesScatter(void* virtAddr, size_t size, uint32_t flags, const uintptr_t* physAddrs) {
    if (!physAddrs) return 0;
    return XMemMapPhysicalPages(virtAddr, size, flags, *physAddrs);
}

GDK_API int __stdcall XMemTransferMemory(void* dst, const void* src, size_t size) {
    if (dst && src && size > 0) {
        uint8_t* d = (uint8_t*)dst;
        const uint8_t* s = (const uint8_t*)src;
        while (size--) *d++ = *s++;
    }
    return 1;
}

GDK_API int __stdcall XMemGetWorkingSetStatistics(void* outStats) {
    if (outStats) {
        uint64_t* q = (uint64_t*)outStats;
        *(q + 0) = g_committedBytes; *(q + 1) = MAX_COMMIT_BUDGET;
    }
    return 1;
}

GDK_API int __stdcall XMemIsToolsMemAvailable(void) { return 0; }