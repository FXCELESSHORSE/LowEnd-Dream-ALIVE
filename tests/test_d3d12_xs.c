#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <dxgi1_4.h>
#include <stdio.h>
#include <stdint.h>
#include "../gdk_layer/include/gdk_compat.h"

static int AbsDiff(int a, int b) { return a > b ? (a - b) : (b - a); }

int main(void) {
    int exitCode = 1;
    HMODULE h = NULL;
    ID3D12Debug* debugCtrl = NULL;
    IDXGIFactory4* factory = NULL;
    IDXGIAdapter1* adapter = NULL;
    ID3D12Device* realDev = NULL;
    ID3D12DebugDevice* debugDev = NULL;
    ID3D12InfoQueue* infoQueue = NULL;
    ID3D12CommandAllocator* wrapAlloc = NULL;
    ID3D12Fence* wrapFence = NULL;
    HWND hwnd = NULL;
    uint8_t* pixelBuf = NULL;
    int rendererInited = 0;

    __typeof__(D3D12Xs_CreateWrappedDevice)* fnWrap     = NULL;
    __typeof__(D3D12Xs_GetWrappedDevice)*    fnGetWrap  = NULL;
    __typeof__(D3D12Xs_InitRenderer)*        fnInit     = NULL;
    __typeof__(D3D12Xs_RenderClearFrame)*    fnRender   = NULL;
    __typeof__(D3D12Xs_ReadbackLastFrame)*   fnReadback = NULL;
    __typeof__(D3D12Xs_ShutdownRenderer)*    fnShut     = NULL;

    // Ativa camada de depuracao D3D12 se disponivel no sistema
    int debugEnabled = 0;
    if (SUCCEEDED(D3D12GetDebugInterface(&IID_ID3D12Debug, (void**)&debugCtrl)) && debugCtrl) {
        ID3D12Debug_EnableDebugLayer(debugCtrl);
        debugEnabled = 1;
    }

    h = LoadLibraryW(L"C:/Jogos/GTA6-PC-Port/build/gdk/d3d12_xs.dll");
    if (!h) {
        printf("[FALHA] Nao carregou d3d12_xs.dll\n");
        goto cleanup;
    }

    fnWrap     = (__typeof__(D3D12Xs_CreateWrappedDevice)*)(void*)GetProcAddress(h, "D3D12Xs_CreateWrappedDevice");
    fnGetWrap  = (__typeof__(D3D12Xs_GetWrappedDevice)*)(void*)GetProcAddress(h, "D3D12Xs_GetWrappedDevice");
    fnInit     = (__typeof__(D3D12Xs_InitRenderer)*)(void*)GetProcAddress(h, "D3D12Xs_InitRenderer");
    fnRender   = (__typeof__(D3D12Xs_RenderClearFrame)*)(void*)GetProcAddress(h, "D3D12Xs_RenderClearFrame");
    fnReadback = (__typeof__(D3D12Xs_ReadbackLastFrame)*)(void*)GetProcAddress(h, "D3D12Xs_ReadbackLastFrame");
    fnShut     = (__typeof__(D3D12Xs_ShutdownRenderer)*)(void*)GetProcAddress(h, "D3D12Xs_ShutdownRenderer");

    if (!fnWrap || !fnGetWrap || !fnInit || !fnRender || !fnReadback || !fnShut) {
        printf("[FALHA] Simbolos ausentes em d3d12_xs.dll\n");
        goto cleanup;
    }

    if (FAILED(CreateDXGIFactory1(&IID_IDXGIFactory4, (void**)&factory))) {
        printf("[FALHA] CreateDXGIFactory1\n");
        goto cleanup;
    }

    DXGI_ADAPTER_DESC1 desc;
    ZeroMemory(&desc, sizeof(desc));
    for (UINT i = 0; IDXGIFactory4_EnumAdapters1(factory, i, &adapter) != DXGI_ERROR_NOT_FOUND; i++) {
        IDXGIAdapter1_GetDesc1(adapter, &desc);
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) { IDXGIAdapter1_Release(adapter); adapter = NULL; continue; }
        if (SUCCEEDED(D3D12CreateDevice((IUnknown*)adapter, D3D_FEATURE_LEVEL_12_0, &IID_ID3D12Device, NULL))) break;
        IDXGIAdapter1_Release(adapter);
        adapter = NULL;
    }

    if (!adapter || FAILED(D3D12CreateDevice((IUnknown*)adapter, D3D_FEATURE_LEVEL_12_0, &IID_ID3D12Device, (void**)&realDev))) {
        printf("[FALHA] D3D12CreateDevice FL 12_0\n");
        goto cleanup;
    }

    ID3D12Device_QueryInterface(realDev, &IID_ID3D12DebugDevice, (void**)&debugDev);
    ID3D12Device_QueryInterface(realDev, &IID_ID3D12InfoQueue, (void**)&infoQueue);

    // 1. Testa criacao real de objetos diretamente pelo wrappedDev
    ID3D12Device* wrappedDev = (ID3D12Device*)fnWrap(realDev);
    if (!wrappedDev ||
FAILED(ID3D12Device_CreateCommandAllocator(wrappedDev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator, (void**)&wrapAlloc)) ||
FAILED(ID3D12Device_CreateFence(wrappedDev, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void**)&wrapFence))) {
printf("[FALHA] Criacao de objetos via wrappedDev falhou\n");
goto cleanup;
}
printf("[1/3 OK] Objetos criados diretamente pelo wrappedDev na GPU: %ls (DebugLayer=%s).\n",
desc.Description, debugEnabled ? "ATIVA" : "INDISPONIVEL");
// 2. Renderiza frame no backbuffer real do SwapChain e realiza readback sincronizado
WNDCLASSW wc;
ZeroMemory(&wc, sizeof(wc));
wc.lpfnWndProc = DefWindowProcW;
wc.hInstance = GetModuleHandleW(NULL);
wc.lpszClassName = L"LowEndDreamD3D12RealReadbackClass";
RegisterClassW(&wc);
hwnd = CreateWindowExW(0, wc.lpszClassName, L"Readback Real D3D12Xs", WS_OVERLAPPEDWINDOW, 100, 100, 128, 128, NULL, NULL, wc.hInstance, NULL);
if (!hwnd || !fnInit(hwnd, 128, 128, realDev, factory)) {
printf("[FALHA] D3D12Xs_InitRenderer\n");
goto cleanup;
}
rendererInited = 1;
if (!fnRender(0.25f, 0.50f, 0.75f, 1.0f)) {
printf("[FALHA] D3D12Xs_RenderClearFrame\n");
goto cleanup;
}
uint32_t rbW = 0, rbH = 0, rbPitch = 0;
fnReadback(NULL, 0, &rbW, &rbH, &rbPitch);
if (rbW != 128 || rbH != 128 || rbPitch < 512) {
printf("[FALHA] Metadados invalidos do backbuffer (%ux%u, pitch=%u)\n", rbW, rbH, rbPitch);
goto cleanup;
}
uint32_t totalBytes = rbPitch * rbH;
pixelBuf = (uint8_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, totalBytes);
if (!pixelBuf || !fnReadback(pixelBuf, totalBytes, &rbW, &rbH, &rbPitch)) {
printf("[FALHA] D3D12Xs_ReadbackLastFrame falhou na leitura dos pixels\n");
goto cleanup;
}
// Verifica pixel (0,0), pixel central (64,64) e ultimo pixel (127,127)
size_t off0   = 0;
size_t offMid = (64U * rbPitch) + (64U * 4U);
size_t offEnd = (127U * rbPitch) + (127U * 4U);
uint8_t r0 = *(pixelBuf + off0 + 0), g0 = *(pixelBuf + off0 + 1), b0 = *(pixelBuf + off0 + 2), a0 = *(pixelBuf + off0 + 3);
uint8_t rm = *(pixelBuf + offMid + 0), gm = *(pixelBuf + offMid + 1), bm = *(pixelBuf + offMid + 2), am = *(pixelBuf + offMid + 3);
uint8_t re = *(pixelBuf + offEnd + 0), ge = *(pixelBuf + offEnd + 1), be = *(pixelBuf + offEnd + 2), ae = *(pixelBuf + offEnd + 3);
if (AbsDiff(r0, 64) > 2 || AbsDiff(g0, 128) > 2 || AbsDiff(b0, 191) > 2 || a0 != 255 ||
AbsDiff(rm, 64) > 2 || AbsDiff(gm, 128) > 2 || AbsDiff(bm, 191) > 2 || am != 255 ||
AbsDiff(re, 64) > 2 || AbsDiff(ge, 128) > 2 || AbsDiff(be, 191) > 2 || ae != 255) {
printf("[FALHA] Pixels divergentes no backbuffer: (0,0)=(%u,%u,%u,%u) (64,64)=(%u,%u,%u,%u) (127,127)=(%u,%u,%u,%u)\n",
r0, g0, b0, a0, rm, gm, bm, am, re, ge, be, ae);
goto cleanup;
}
printf("[2/3 OK] Readback do backbuffer real comprovado! (0,0)=(%u,%u,%u,%u), (64,64)=(%u,%u,%u,%u), (127,127)=(%u,%u,%u,%u).\n",
r0, g0, b0, a0, rm, gm, bm, am, re, ge, be, ae);
// 3. Teardown deterministico + diagnostico ID3D12Debug / InfoQueue
fnShut();
rendererInited = 0;
if (wrapFence) { ID3D12Fence_Release(wrapFence); wrapFence = NULL; }
if (wrapAlloc) { ID3D12CommandAllocator_Release(wrapAlloc); wrapAlloc = NULL; }
UINT64 d3dErrors = 0;
if (infoQueue) {
UINT64 numMsgs = ID3D12InfoQueue_GetNumStoredMessages(infoQueue);
for (UINT64 m = 0; m < numMsgs; m++) {
SIZE_T msgLen = 0;
ID3D12InfoQueue_GetMessage(infoQueue, m, NULL, &msgLen);
if (msgLen > 0) {
D3D12_MESSAGE* msg = (D3D12_MESSAGE*)HeapAlloc(GetProcessHeap(), 0, msgLen);
if (msg) {
if (SUCCEEDED(ID3D12InfoQueue_GetMessage(infoQueue, m, msg, &msgLen))) {
if (msg->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) {
printf("[D3D12-ERROR] %s\n", msg->pDescription);
d3dErrors++;
}
}
HeapFree(GetProcessHeap(), 0, msg);
}
}
}
}
if (d3dErrors > 0) {
printf("[FALHA] InfoQueue reportou %llu erros de validacao D3D12\n", (unsigned long long)d3dErrors);
goto cleanup;
}
if (debugDev) {
ID3D12DebugDevice_ReportLiveDeviceObjects(debugDev, D3D12_RLDO_SUMMARY | D3D12_RLDO_IGNORE_INTERNAL);
}
printf("[3/3 OK] Diagnostico D3D12Debug/InfoQueue concluido com 0 erros de validacao!\n");
exitCode = 0;
cleanup:
if (rendererInited && fnShut) fnShut();
if (pixelBuf) HeapFree(GetProcessHeap(), 0, pixelBuf);
if (hwnd) DestroyWindow(hwnd);
if (wrapFence) ID3D12Fence_Release(wrapFence);
if (wrapAlloc) ID3D12CommandAllocator_Release(wrapAlloc);
if (infoQueue) ID3D12InfoQueue_Release(infoQueue);
if (debugDev) ID3D12DebugDevice_Release(debugDev);
if (realDev) ID3D12Device_Release(realDev);
if (adapter) IDXGIAdapter1_Release(adapter);
if (factory) IDXGIFactory4_Release(factory);
if (h) FreeLibrary(h);
if (debugCtrl) ID3D12Debug_Release(debugCtrl);
return exitCode;
}
