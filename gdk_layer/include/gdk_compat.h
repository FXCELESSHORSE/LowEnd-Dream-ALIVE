#pragma once
#include <stdint.h>
#include <stddef.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#define GDK_API __declspec(dllexport)

typedef struct GdkRuntimeContext {
    HWND     targetHwnd;
    uint32_t width;
    uint32_t height;
    uint32_t featureLevel;
    void*    realD3D12Device;
    void*    realCommandQueue;
} GdkRuntimeContext;

typedef struct XcrdMappedPackage {
    HANDLE   hFile;
    HANDLE   hMapping;
    uint64_t fileSize;
    void*    baseView;
} XcrdMappedPackage;

GDK_API int    __stdcall GdkMiniDbg_Init(GdkRuntimeContext* ctx);
GDK_API void*  __stdcall GdkMiniDbg_GetContext(void);
GDK_API void*  __stdcall D3D12Xs_CreateWrappedDevice(void* realDevice);
GDK_API void*  __stdcall D3D12Xs_GetWrappedDevice(void);
GDK_API int    __stdcall D3D12Xs_InitRenderer(HWND hwnd, uint32_t width, uint32_t height, void* realDevice, void* dxgiFactory);
GDK_API int    __stdcall D3D12Xs_RenderClearFrame(float r, float g, float b, float a);
GDK_API void   __stdcall D3D12Xs_ShutdownRenderer(void);
GDK_API int    __stdcall D3D12Xs_ReadbackLastFrame(void* outRgbaBuffer, uint32_t bufferSize, uint32_t* outWidth, uint32_t* outHeight, uint32_t* outRowPitch);


GDK_API HANDLE      __stdcall XcrdOpenPackageW(const wchar_t* path);
GDK_API int         __stdcall XcrdReadChunk(HANDLE hFile, uint64_t offset, void* buffer, uint32_t bytesToRead, uint32_t* bytesRead);
GDK_API void        __stdcall XcrdClosePackage(HANDLE hFile);
GDK_API int         __stdcall XcrdOpenMappedPackageW(const wchar_t* path, XcrdMappedPackage* outPkg);
GDK_API const void* __stdcall XcrdGetZeroCopyPointer(XcrdMappedPackage* pkg, uint64_t offset, uint64_t size);
GDK_API void        __stdcall XcrdCloseMappedPackage(XcrdMappedPackage* pkg);

GDK_API void*  __stdcall XMemAllocTracked(size_t size, uint64_t attributes);
GDK_API void*  __stdcall XMemFreeTracked(void* ptr, uint64_t attributes);
