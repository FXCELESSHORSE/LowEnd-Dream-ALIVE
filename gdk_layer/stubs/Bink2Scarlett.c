#include "gdk_compat.h"
static uint32_t g_binkDummy;
GDK_API int __stdcall BinkScarlett_Open(const char* f, HWND h, uint32_t w, uint32_t ht) { (void)f; (void)h; (void)w; (void)ht; return 1; }
GDK_API int __stdcall BinkScarlett_DoFrame(void) { return 1; }
GDK_API void __stdcall BinkScarlett_Close(void) {}
GDK_API void* __stdcall BinkOpenWithOptions(const char* n, void* o, uint32_t fl) { (void)n; (void)o; (void)fl; g_binkDummy = 1280; return &g_binkDummy; }
GDK_API void __stdcall BinkClose(void* b) { (void)b; }
GDK_API int __stdcall BinkDoFrame(void* b) { (void)b; return 0; }
GDK_API int __stdcall BinkDoFrameAsyncMulti(void* b, uint32_t* t, int c) { (void)b; (void)t; (void)c; return 1; }
GDK_API int __stdcall BinkDoFrameAsyncWait(void* b, int u) { (void)b; (void)u; return 1; }
GDK_API void __stdcall BinkFreeGlobals(void) {}
GDK_API void __stdcall BinkGetFrameBuffersInfo(void* b, void* info) { (void)b; if (info) { uint32_t* p = (uint32_t*)info; *(p+0)=1280; *(p+1)=720; *(p+2)=300; } }
GDK_API uint32_t __stdcall BinkGetKeyFrame(void* b, uint32_t f, int fl) { (void)b; (void)f; (void)fl; return 1; }
GDK_API void __stdcall BinkGetPlatformInfo(int p, void* o) { (void)p; (void)o; }
GDK_API void __stdcall BinkGoto(void* b, uint32_t f, int fl) { (void)b; (void)f; (void)fl; }
GDK_API void __stdcall BinkNextFrame(void* b) { (void)b; }
GDK_API int __stdcall BinkPause(void* b, int p) { (void)b; (void)p; return 0; }
GDK_API void __stdcall BinkRegisterFrameBuffers(void* b, void* bufs) { (void)b; (void)bufs; }
GDK_API int __stdcall BinkRequestStopAsyncThreadsMulti(uint32_t* t, int c) { (void)t; (void)c; return 1; }
GDK_API void __stdcall BinkSetMemory(void* a, void* f) { (void)a; (void)f; }
GDK_API void __stdcall BinkSetOSFileCallbacks(void* o, void* r, void* s, void* c, void* g) { (void)o; (void)r; (void)s; (void)c; (void)g; }
GDK_API void __stdcall BinkSetSoundSystem(void* s, uint64_t p) { (void)s; (void)p; }
GDK_API void __stdcall BinkSetVolume(void* b, uint32_t t, int v) { (void)b; (void)t; (void)v; }
GDK_API void __stdcall BinkSetWillLoop(void* b, int l) { (void)b; (void)l; }
GDK_API int  __stdcall BinkShouldSkip(void* b) { (void)b; return 0; }
GDK_API int  __stdcall BinkStartAsyncThread(int t, void* p) { (void)t; (void)p; return 1; }
GDK_API int  __stdcall BinkWait(void* b) { (void)b; return 0; }
GDK_API int  __stdcall BinkWaitStopAsyncThreadsMulti(uint32_t* t, int c) { (void)t; (void)c; return 1; }
