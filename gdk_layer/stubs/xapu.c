#include "gdk_compat.h"
GDK_API int __stdcall XAPUCreateInstance(void* p) { (void)p; return 0; }
GDK_API int __stdcall XApuConnect(void* a, void* b) { (void)a; (void)b; return 0; }
GDK_API int __stdcall XApuDequeueResult(void* a, void* b) { (void)a; (void)b; return 0; }
GDK_API int __stdcall XApuDisconnect(void* a) { (void)a; return 0; }
GDK_API int __stdcall XApuEnqueueCommand(void* a, void* b) { (void)a; (void)b; return 0; }
GDK_API uint32_t __stdcall XApuGetResultCount(void* a) { (void)a; return 0; }