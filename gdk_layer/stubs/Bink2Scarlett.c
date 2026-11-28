#include "gdk_compat.h"

static HWND g_binkHwnd = NULL;
static uint32_t g_binkWidth = 1280;
static uint32_t g_binkHeight = 720;

GDK_API int __stdcall BinkScarlett_Open(const char* filename, HWND hwnd, uint32_t width, uint32_t height) {
    (void)filename;
    g_binkHwnd = hwnd;
    g_binkWidth = width ? width : 1280;
    g_binkHeight = height ? height : 720;
    OutputDebugStringA("[LowEnd-Dream-ALIVE] Bink2Scarlett: Stream 1280x720 vinculado.\n");
    return 1;
}

GDK_API int __stdcall BinkScarlett_DoFrame(void) { return 1; }
GDK_API void __stdcall BinkScarlett_Close(void) { g_binkHwnd = NULL; }
