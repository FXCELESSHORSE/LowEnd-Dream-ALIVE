#include "gdk_compat.h"

GDK_API void* __stdcall XMemAllocTracked(size_t size, uint64_t attributes) {
    (void)attributes;
    if (size == 0) size = 16;
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size);
}

GDK_API void* __stdcall XMemFreeTracked(void* ptr, uint64_t attributes) {
    (void)attributes;
    if (ptr) HeapFree(GetProcessHeap(), 0, ptr);
    return NULL;
}
