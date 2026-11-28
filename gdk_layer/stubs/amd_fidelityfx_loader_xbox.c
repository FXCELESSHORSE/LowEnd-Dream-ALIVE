#include "gdk_compat.h"
GDK_API int __stdcall ffxCreateContext(void** c, void* d, void* b) { if (c) *c = 0; (void)d; (void)b; return 0; }
GDK_API int __stdcall ffxDestroyContext(void** c) { if (c) *c = 0; return 0; }
GDK_API int __stdcall ffxDispatch(void** c, void* d) { (void)c; (void)d; return 0; }
GDK_API int __stdcall ffxQuery(void** c, void* q) { (void)c; (void)q; return 0; }