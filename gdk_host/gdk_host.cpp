#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <iostream>
#include <string_view>
#include <cmath>
#include <cstdint>
#include "../gdk_layer/include/gdk_compat.h"

typedef int         (__stdcall *PFN_GdkMiniDbg_Init)(GdkRuntimeContext*);
typedef int         (__stdcall *PFN_D3D12Xs_InitRenderer)(HWND, uint32_t, uint32_t, void*, void*);
typedef int         (__stdcall *PFN_D3D12Xs_RenderClearFrame)(float, float, float, float);
typedef void        (__stdcall *PFN_D3D12Xs_ShutdownRenderer)(void);
typedef int         (__stdcall *PFN_XcrdOpenMappedPackageW)(const wchar_t*, XcrdMappedPackage*);
typedef const void* (__stdcall *PFN_XcrdGetZeroCopyPointer)(XcrdMappedPackage*, uint64_t, uint64_t);
typedef void        (__stdcall *PFN_XcrdCloseMappedPackage)(XcrdMappedPackage*);

static bool g_running = true;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DESTROY || msg == WM_CLOSE || (msg == WM_KEYDOWN && wParam == VK_ESCAPE)) {
        g_running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int main() {
    std::cout << "========================================================\n";
    std::cout << "  LowEnd-Dream-ALIVE | Native DirectX 12 + Zero-Copy I/O\n";
    std::cout << "  Target: AMD Radeon RX 580 8GB | 16GB DDR4 Optimized\n";
    std::cout << "========================================================\n\n";

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.hCursor       = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = L"LowEndDreamAliveD3D12Class";
    RegisterClassExW(&wc);

    RECT wr = { 0, 0, 1280, 720 };
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX, FALSE);

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName,
        L"LowEnd-Dream-ALIVE | Native D3D12 + Zero-Copy MMAP [ESC para sair]",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top,
        nullptr, nullptr, wc.hInstance, nullptr
    );
    ShowWindow(hwnd, SW_SHOW);

    IDXGIFactory4* dxgiFactory = nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&dxgiFactory)))) return 1;

    IDXGIAdapter1* adapter = nullptr;
    DXGI_ADAPTER_DESC1 desc{};
    for (UINT i = 0; dxgiFactory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        adapter->GetDesc1(&desc);
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) { adapter->Release(); adapter = nullptr; continue; }
        if (SUCCEEDED(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_0, IID_ID3D12Device, nullptr))) break;
        adapter->Release(); adapter = nullptr;
    }
    if (!adapter) return 1;

    ID3D12Device* realDevice = nullptr;
    if (FAILED(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&realDevice)))) return 1;

    std::wcout << L"[GPU] " << desc.Description << L" | VRAM: " << (desc.DedicatedVideoMemory / (1024 * 1024)) << L" MB | FL 12_0\n";

    HMODULE hMiniDbg = LoadLibraryW(L"gdk\\mini_dbg.dll");
    HMODULE hD3D12Xs = LoadLibraryW(L"gdk\\d3d12_xs.dll");
    HMODULE hXcrd    = LoadLibraryW(L"gdk\\XCRDAPI.dll");
    if (!hMiniDbg || !hD3D12Xs || !hXcrd) return 1;

    auto fnInitDbg    = (PFN_GdkMiniDbg_Init)GetProcAddress(hMiniDbg, "GdkMiniDbg_Init");
    auto fnInitD3D12  = (PFN_D3D12Xs_InitRenderer)GetProcAddress(hD3D12Xs, "D3D12Xs_InitRenderer");
    auto fnRender     = (PFN_D3D12Xs_RenderClearFrame)GetProcAddress(hD3D12Xs, "D3D12Xs_RenderClearFrame");
    auto fnShutdown   = (PFN_D3D12Xs_ShutdownRenderer)GetProcAddress(hD3D12Xs, "D3D12Xs_ShutdownRenderer");
    auto fnMapOpen    = (PFN_XcrdOpenMappedPackageW)GetProcAddress(hXcrd, "XcrdOpenMappedPackageW");
    auto fnMapPtr     = (PFN_XcrdGetZeroCopyPointer)GetProcAddress(hXcrd, "XcrdGetZeroCopyPointer");
    auto fnMapClose   = (PFN_XcrdCloseMappedPackage)GetProcAddress(hXcrd, "XcrdCloseMappedPackage");

    // Leitura Zero-Copy via Memory-Mapped I/O (0 bytes alocados na RAM DDR4)
    XcrdMappedPackage mappedPkg{};
    if (fnMapOpen(L"..\\assets\\test_pack.xcrd", &mappedPkg)) {
        const char* zeroCopyData = (const char*)fnMapPtr(&mappedPkg, 16, 36);
        if (zeroCopyData) {
            std::string_view sv(zeroCopyData, 36);
            std::cout << "[XCRDAPI MMAP] Zero-Copy View (" << mappedPkg.fileSize << " bytes): \"" << sv << "\"\n";
        }
        fnMapClose(&mappedPkg);
    }

    GdkRuntimeContext ctx{};
    ctx.targetHwnd      = hwnd;
    ctx.width           = 1280;
    ctx.height          = 720;
    ctx.realD3D12Device = realDevice;
    fnInitDbg(&ctx);

    if (!fnInitD3D12(hwnd, 1280, 720, realDevice, dxgiFactory)) return 1;

    MSG msg{};
    uint32_t frameCount = 0;
    while (g_running && frameCount < 180) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!g_running) break;

        float pulse = 0.15f + 0.10f * std::sin(frameCount * 0.05f);
        fnRender(0.05f, pulse, 0.25f, 1.0f);
        frameCount++;
    }

    std::cout << "[OK] " << frameCount << " frames apresentados com Zero-Copy I/O + D3D12!\n";

    fnShutdown();
    realDevice->Release();
    adapter->Release();
    dxgiFactory->Release();
    DestroyWindow(hwnd);
    return 0;
}
