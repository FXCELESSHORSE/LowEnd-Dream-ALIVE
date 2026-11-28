#include "gdk_compat.h"
GDK_API int __stdcall XGComputeTextureLayout(void* p) { (void)p; return 0; }
GDK_API int __stdcall XGCreateTextureComputer(void* a, void** b) { (void)a; if (b) *b = 0; return 0; }
GDK_API int __stdcall XGSuggestSwizzleMode(void* a, void* b, void* c) { (void)a; (void)b; (void)c; return 0; }