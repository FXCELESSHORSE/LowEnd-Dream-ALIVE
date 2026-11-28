#include "gdk_compat.h"
GDK_API int __stdcall ChadDecompressBuffer(void* p) { (void)p; return 0; }
GDK_API int __stdcall XDspActivate(void* a, void* b) { (void)a; (void)b; return 0; }
GDK_API int __stdcall XDspConnectWithMaximumStreamLimit(void* a, uint32_t b, void* c) { (void)a; (void)b; (void)c; return 0; }
GDK_API int __stdcall XDspDeactivate(void* a) { (void)a; return 0; }
GDK_API int __stdcall XDspDisconnect(void* a) { (void)a; return 0; }
GDK_API int __stdcall XDspSubmitCommand(void* a, void* b) { (void)a; (void)b; return 0; }