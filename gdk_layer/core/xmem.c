#include "gdk_compat.h"

static uint64_t g_totalBytes = 0;
static const uint64_t MAX_BUDGET = 11ULL * 1024ULL * 1024ULL * 1024ULL;

GDK_API void* __stdcall XMemAllocTracked(size_t size, uint64_t attributes) {
    (void)attributes;
    if (size == 0) size = 16;
    if (g_totalBytes + size > MAX_BUDGET) return NULL;
    void* p = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (p) g_totalBytes += size;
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
GDK_API void* __stdcall XMemVirtualAlloc(void* addr, size_t size, uint32_t allocType, uint64_t attr, uint32_t protect) {
    (void)addr; (void)allocType; (void)attr; (void)protect;
    return XMemAllocTracked(size, 0);
}
GDK_API int __stdcall XMemAllocatePhysicalPages(size_t size, size_t align, uint32_t flags, uint64_t* outAddr) {
    (void)align; (void)flags;
    void* p = XMemAllocTracked(size, 0);
    if (outAddr) *outAddr = (uint64_t)p;
    return p ? 0 : -2147024882;
}
GDK_API int __stdcall XMemFreePhysicalPages(uint64_t addr, size_t size) {
    (void)size;
    XMemFreeTracked((void*)addr, 0);
    return 0;
}
GDK_API int __stdcall XMemMapPhysicalPages(void* virtAddr, size_t size, uint32_t flags, uint64_t physAddr) {
    (void)virtAddr; (void)size; (void)flags; (void)physAddr; return 0;
}
GDK_API int __stdcall XMemMapPhysicalPagesScatter(void* virtAddr, size_t size, uint32_t flags, const uint64_t* physAddrs) {
    (void)virtAddr; (void)size; (void)flags; (void)physAddrs; return 0;
}
GDK_API int __stdcall XMemTransferMemory(void* dst, const void* src, size_t size) {
    if (dst && src && size > 0) {
        uint8_t* d = (uint8_t*)dst;
        const uint8_t* s = (const uint8_t*)src;
        while (size--) *d++ = *s++;
    }
    return 0;
}
GDK_API int __stdcall XMemGetWorkingSetStatistics(void* outStats) {
    if (outStats) {
        uint64_t* q = (uint64_t*)outStats;
        q[0] = g_totalBytes;
        q[1] = MAX_BUDGET;
    }
    return 0;
}
GDK_API int __stdcall XMemIsToolsMemAvailable(void) { return 0; }