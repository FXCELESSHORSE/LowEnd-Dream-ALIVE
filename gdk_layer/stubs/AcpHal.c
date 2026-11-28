#include "gdk_compat.h"
GDK_API int __stdcall AcpHalAllocateShapeContexts(void* p) { (void)p; return 0; }
GDK_API int __stdcall AcpHalCreate(void** p) { if (p) *p = 0; return 0; }
GDK_API int __stdcall AcpHalReleaseShapeContexts(void* p) { (void)p; return 0; }
GDK_API void* __stdcall ApuAlloc(size_t s, size_t a, uint32_t f) { (void)a; (void)f; return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, s ? s : 16); }
GDK_API int __stdcall ApuCreateHeap(size_t s, uint32_t f) { (void)s; (void)f; return 0; }
GDK_API void __stdcall ApuFree(void* p) { if (p) HeapFree(GetProcessHeap(), 0, p); }
GDK_API int __stdcall ApuIsVirtualAddressValid(void* p) { return p ? 1 : 0; }
GDK_API uint64_t __stdcall ApuMapApuAddress(uint64_t a) { return a; }
GDK_API uint64_t __stdcall ApuMapVirtualAddress(void* p) { return (uint64_t)p; }