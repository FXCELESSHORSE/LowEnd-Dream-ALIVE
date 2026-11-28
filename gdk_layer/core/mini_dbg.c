#include "gdk_compat.h"

static GdkRuntimeContext g_ctx;

static void mem_zero_bytes(void* dst, size_t len) {
    uint8_t* p = (uint8_t*)dst;
    while (len--) { *p++ = 0; }
}

GDK_API int __stdcall GdkMiniDbg_Init(GdkRuntimeContext* ctx) {
    mem_zero_bytes(&g_ctx, sizeof(g_ctx));
    if (ctx) {
        g_ctx.targetHwnd       = ctx->targetHwnd;
        g_ctx.width            = ctx->width ? ctx->width : 1280;
        g_ctx.height           = ctx->height ? ctx->height : 720;
        g_ctx.realD3D12Device  = ctx->realD3D12Device;
        g_ctx.realCommandQueue = ctx->realCommandQueue;
    } else {
        g_ctx.width  = 1280;
        g_ctx.height = 720;
    }
    g_ctx.featureLevel = 0xC000;
    OutputDebugStringA("[LowEnd-Dream-ALIVE] mini_dbg: Runtime GDK inicializado (FL 12_0).\n");
    return 1;
}

GDK_API void* __stdcall GdkMiniDbg_GetContext(void) {
    return &g_ctx;
}
