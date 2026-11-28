int _fltused = 0;
#define COBJMACROS
#include <initguid.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include "gdk_compat.h"

void* g_realDevice = NULL;

typedef struct ID3D12DeviceXsWrapper { void** lpVtbl; } ID3D12DeviceXsWrapper;

#define DEFINE_D3D12_THUNK(IDX) \
    __attribute__((naked)) void D3D12Xs_Thunk_##IDX(void) { \
        __asm__ volatile ("movq g_realDevice(%rip), %rcx\n\t movq (%rcx), %rax\n\t jmpq *" #IDX "*8(%rax)\n\t"); \
    }

DEFINE_D3D12_THUNK(0)  DEFINE_D3D12_THUNK(1)  DEFINE_D3D12_THUNK(2)  DEFINE_D3D12_THUNK(3)
DEFINE_D3D12_THUNK(4)  DEFINE_D3D12_THUNK(5)  DEFINE_D3D12_THUNK(6)  DEFINE_D3D12_THUNK(7)
DEFINE_D3D12_THUNK(8)  DEFINE_D3D12_THUNK(9)  DEFINE_D3D12_THUNK(10) DEFINE_D3D12_THUNK(11)
DEFINE_D3D12_THUNK(12) DEFINE_D3D12_THUNK(13) DEFINE_D3D12_THUNK(14) DEFINE_D3D12_THUNK(15)
DEFINE_D3D12_THUNK(16) DEFINE_D3D12_THUNK(17) DEFINE_D3D12_THUNK(18) DEFINE_D3D12_THUNK(19)
DEFINE_D3D12_THUNK(20) DEFINE_D3D12_THUNK(21) DEFINE_D3D12_THUNK(22) DEFINE_D3D12_THUNK(23)
DEFINE_D3D12_THUNK(24) DEFINE_D3D12_THUNK(25) DEFINE_D3D12_THUNK(26) DEFINE_D3D12_THUNK(27)
DEFINE_D3D12_THUNK(28) DEFINE_D3D12_THUNK(29) DEFINE_D3D12_THUNK(30) DEFINE_D3D12_THUNK(31)
DEFINE_D3D12_THUNK(32) DEFINE_D3D12_THUNK(33) DEFINE_D3D12_THUNK(34) DEFINE_D3D12_THUNK(35)
DEFINE_D3D12_THUNK(36) DEFINE_D3D12_THUNK(37) DEFINE_D3D12_THUNK(38) DEFINE_D3D12_THUNK(39)
DEFINE_D3D12_THUNK(40) DEFINE_D3D12_THUNK(41) DEFINE_D3D12_THUNK(42) DEFINE_D3D12_THUNK(43)

static void* g_xsVtbl[44] = {
    (void*)D3D12Xs_Thunk_0,  (void*)D3D12Xs_Thunk_1,  (void*)D3D12Xs_Thunk_2,  (void*)D3D12Xs_Thunk_3,
    (void*)D3D12Xs_Thunk_4,  (void*)D3D12Xs_Thunk_5,  (void*)D3D12Xs_Thunk_6,  (void*)D3D12Xs_Thunk_7,
    (void*)D3D12Xs_Thunk_8,  (void*)D3D12Xs_Thunk_9,  (void*)D3D12Xs_Thunk_10, (void*)D3D12Xs_Thunk_11,
    (void*)D3D12Xs_Thunk_12, (void*)D3D12Xs_Thunk_13, (void*)D3D12Xs_Thunk_14, (void*)D3D12Xs_Thunk_15,
    (void*)D3D12Xs_Thunk_16, (void*)D3D12Xs_Thunk_17, (void*)D3D12Xs_Thunk_18, (void*)D3D12Xs_Thunk_19,
    (void*)D3D12Xs_Thunk_20, (void*)D3D12Xs_Thunk_21, (void*)D3D12Xs_Thunk_22, (void*)D3D12Xs_Thunk_23,
    (void*)D3D12Xs_Thunk_24, (void*)D3D12Xs_Thunk_25, (void*)D3D12Xs_Thunk_26, (void*)D3D12Xs_Thunk_27,
    (void*)D3D12Xs_Thunk_28, (void*)D3D12Xs_Thunk_29, (void*)D3D12Xs_Thunk_30, (void*)D3D12Xs_Thunk_31,
    (void*)D3D12Xs_Thunk_32, (void*)D3D12Xs_Thunk_33, (void*)D3D12Xs_Thunk_34, (void*)D3D12Xs_Thunk_35,
    (void*)D3D12Xs_Thunk_36, (void*)D3D12Xs_Thunk_37, (void*)D3D12Xs_Thunk_38, (void*)D3D12Xs_Thunk_39,
    (void*)D3D12Xs_Thunk_40, (void*)D3D12Xs_Thunk_41, (void*)D3D12Xs_Thunk_42, (void*)D3D12Xs_Thunk_43
};

static ID3D12DeviceXsWrapper g_wrappedDevice = { g_xsVtbl };

#define FRAME_COUNT 2
static ID3D12CommandQueue*        g_cmdQueue    = NULL;
static IDXGISwapChain3*           g_swapChain   = NULL;
static ID3D12DescriptorHeap*      g_rtvHeap     = NULL;
static ID3D12Resource*            g_renderTargets[FRAME_COUNT] = { NULL, NULL };
static ID3D12CommandAllocator*    g_cmdAlloc    = NULL;
static ID3D12GraphicsCommandList* g_cmdList     = NULL;
static ID3D12Fence*               g_fence       = NULL;
static HANDLE                     g_fenceEvent  = NULL;
static UINT64                     g_fenceValue  = 0;
static UINT                       g_rtvDescSize = 0;
static UINT                       g_rtWidth = 0;
static UINT                       g_rtHeight = 0;
static UINT                       g_lastRenderedIdx = 0;

static void mem_zero_local(void* dst, size_t n) {
    uint8_t* p = (uint8_t*)dst;
    while (n--) *p++ = 0;
}

static void WaitForGpuIdle(void) {
    if (!g_cmdQueue || !g_fence || !g_fenceEvent) return;
    g_fenceValue++;
    ID3D12CommandQueue_Signal(g_cmdQueue, g_fence, g_fenceValue);
    if (ID3D12Fence_GetCompletedValue(g_fence) < g_fenceValue) {
        ID3D12Fence_SetEventOnCompletion(g_fence, g_fenceValue, g_fenceEvent);
        WaitForSingleObject(g_fenceEvent, INFINITE);
    }
}

GDK_API void* __stdcall D3D12Xs_CreateWrappedDevice(void* realDevice) { g_realDevice = realDevice; return &g_wrappedDevice; }
GDK_API void* __stdcall D3D12Xs_GetWrappedDevice(void) { return &g_wrappedDevice; }

GDK_API int __stdcall D3D12Xs_InitRenderer(HWND hwnd, uint32_t width, uint32_t height, void* realDevice, void* dxgiFactoryPtr) {
    if (!hwnd || !realDevice || !dxgiFactoryPtr) return 0;
    g_realDevice = realDevice;
    ID3D12Device* dev = (ID3D12Device*)&g_wrappedDevice;
    IDXGIFactory4* factory = (IDXGIFactory4*)dxgiFactoryPtr;

    D3D12_COMMAND_QUEUE_DESC qDesc;
    mem_zero_local(&qDesc, sizeof(qDesc));
    qDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(ID3D12Device_CreateCommandQueue(dev, &qDesc, &IID_ID3D12CommandQueue, (void**)&g_cmdQueue))) return 0;

    DXGI_SWAP_CHAIN_DESC1 scDesc;
    mem_zero_local(&scDesc, sizeof(scDesc));
    scDesc.BufferCount = FRAME_COUNT; scDesc.Width = width; scDesc.Height = height;
    scDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; scDesc.SampleDesc.Count = 1;

    IDXGISwapChain1* sc1 = NULL;
    if (FAILED(IDXGIFactory4_CreateSwapChainForHwnd(factory, (IUnknown*)g_cmdQueue, hwnd, &scDesc, NULL, NULL, &sc1))) return 0;
    IDXGIFactory4_MakeWindowAssociation(factory, hwnd, DXGI_MWA_NO_ALT_ENTER);
    IDXGISwapChain1_QueryInterface(sc1, &IID_IDXGISwapChain3, (void**)&g_swapChain);
    IDXGISwapChain1_Release(sc1);

    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc;
    mem_zero_local(&rtvHeapDesc, sizeof(rtvHeapDesc));
    rtvHeapDesc.NumDescriptors = FRAME_COUNT; rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    if (FAILED(ID3D12Device_CreateDescriptorHeap(dev, &rtvHeapDesc, &IID_ID3D12DescriptorHeap, (void**)&g_rtvHeap))) return 0;
    g_rtvDescSize = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
    ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(g_rtvHeap, &rtvHandle);
    for (UINT i = 0; i < FRAME_COUNT; i++) {
        if (FAILED(IDXGISwapChain3_GetBuffer(g_swapChain, i, &IID_ID3D12Resource, (void**)&g_renderTargets[i]))) return 0;
        ID3D12Device_CreateRenderTargetView(dev, g_renderTargets[i], NULL, rtvHandle);
        rtvHandle.ptr += g_rtvDescSize;
    }

    if (FAILED(ID3D12Device_CreateCommandAllocator(dev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator, (void**)&g_cmdAlloc))) return 0;
    if (FAILED(ID3D12Device_CreateCommandList(dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_cmdAlloc, NULL, &IID_ID3D12GraphicsCommandList, (void**)&g_cmdList))) return 0;
    ID3D12GraphicsCommandList_Close(g_cmdList);

    if (FAILED(ID3D12Device_CreateFence(dev, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void**)&g_fence))) return 0;
    g_rtWidth = width;
    g_rtHeight = height;
    g_lastRenderedIdx = 0;
    g_fenceEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
    return 1;
}

GDK_API int __stdcall D3D12Xs_RenderClearFrame(float r, float g, float b, float a) {
    if (!g_swapChain || !g_cmdAlloc || !g_cmdList || !g_cmdQueue) return 0;
    UINT backBufferIdx = IDXGISwapChain3_GetCurrentBackBufferIndex(g_swapChain);
    ID3D12CommandAllocator_Reset(g_cmdAlloc);
    ID3D12GraphicsCommandList_Reset(g_cmdList, g_cmdAlloc, NULL);

    D3D12_RESOURCE_BARRIER barrier;
    mem_zero_local(&barrier, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = g_renderTargets[backBufferIdx];
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    ID3D12GraphicsCommandList_ResourceBarrier(g_cmdList, 1, &barrier);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
    ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(g_rtvHeap, &rtvHandle);
    rtvHandle.ptr += (SIZE_T)backBufferIdx * g_rtvDescSize;
    const float clearColor[4] = { r, g, b, a };
    ID3D12GraphicsCommandList_ClearRenderTargetView(g_cmdList, rtvHandle, clearColor, 0, NULL);

    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    ID3D12GraphicsCommandList_ResourceBarrier(g_cmdList, 1, &barrier);
    ID3D12GraphicsCommandList_Close(g_cmdList);

    ID3D12CommandList* ppLists[1] = { (ID3D12CommandList*)g_cmdList };
    ID3D12CommandQueue_ExecuteCommandLists(g_cmdQueue, 1, ppLists);
    g_lastRenderedIdx = backBufferIdx;
    IDXGISwapChain3_Present(g_swapChain, 1, 0);
    WaitForGpuIdle();
    return 1;
}


GDK_API int __stdcall D3D12Xs_ReadbackLastFrame(void* outRgbaBuffer, uint32_t bufferSize, uint32_t* outWidth, uint32_t* outHeight, uint32_t* outRowPitch) {
    if (!g_swapChain || !g_cmdAlloc || !g_cmdList || !g_cmdQueue || g_rtWidth == 0 || g_rtHeight == 0) return 0;
    ID3D12Device* dev = (ID3D12Device*)&g_wrappedDevice;
    ID3D12Resource* targetRt = *(g_renderTargets + g_lastRenderedIdx);
    if (!targetRt) return 0;

    UINT rowPitch = (g_rtWidth * 4U + 255U) & ~255U;
    UINT totalSize = rowPitch * g_rtHeight;
    if (outWidth) *outWidth = g_rtWidth;
    if (outHeight) *outHeight = g_rtHeight;
    if (outRowPitch) *outRowPitch = rowPitch;
    if (!outRgbaBuffer || bufferSize < totalSize) return 0;

    D3D12_HEAP_PROPERTIES rbHeap;
    mem_zero_local(&rbHeap, sizeof(rbHeap));
    rbHeap.Type = D3D12_HEAP_TYPE_READBACK;

    D3D12_RESOURCE_DESC rbDesc;
    mem_zero_local(&rbDesc, sizeof(rbDesc));
    rbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rbDesc.Width = (UINT64)totalSize;
    rbDesc.Height = 1;
    rbDesc.DepthOrArraySize = 1;
    rbDesc.MipLevels = 1;
    rbDesc.SampleDesc.Count = 1;
    rbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    ID3D12Resource* rbBuf = NULL;
    if (FAILED(ID3D12Device_CreateCommittedResource(dev, &rbHeap, D3D12_HEAP_FLAG_NONE, &rbDesc, D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource, (void**)&rbBuf)) || !rbBuf) {
        return 0;
    }

    ID3D12CommandAllocator_Reset(g_cmdAlloc);
    ID3D12GraphicsCommandList_Reset(g_cmdList, g_cmdAlloc, NULL);

    D3D12_RESOURCE_BARRIER bar;
    mem_zero_local(&bar, sizeof(bar));
    bar.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bar.Transition.pResource = targetRt;
    bar.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    bar.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    bar.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    ID3D12GraphicsCommandList_ResourceBarrier(g_cmdList, 1, &bar);

    D3D12_TEXTURE_COPY_LOCATION srcLoc;
    mem_zero_local(&srcLoc, sizeof(srcLoc));
    srcLoc.pResource = targetRt;
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    srcLoc.SubresourceIndex = 0;

    D3D12_TEXTURE_COPY_LOCATION dstLoc;
    mem_zero_local(&dstLoc, sizeof(dstLoc));
    dstLoc.pResource = rbBuf;
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dstLoc.PlacedFootprint.Offset = 0;
    dstLoc.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    dstLoc.PlacedFootprint.Footprint.Width = g_rtWidth;
    dstLoc.PlacedFootprint.Footprint.Height = g_rtHeight;
    dstLoc.PlacedFootprint.Footprint.Depth = 1;
    dstLoc.PlacedFootprint.Footprint.RowPitch = rowPitch;

    ID3D12GraphicsCommandList_CopyTextureRegion(g_cmdList, &dstLoc, 0, 0, 0, &srcLoc, NULL);

    bar.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
    bar.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    ID3D12GraphicsCommandList_ResourceBarrier(g_cmdList, 1, &bar);
    ID3D12GraphicsCommandList_Close(g_cmdList);

    ID3D12CommandList* cmdPtr = (ID3D12CommandList*)g_cmdList;
    ID3D12CommandQueue_ExecuteCommandLists(g_cmdQueue, 1, &cmdPtr);
    WaitForGpuIdle();

    void* mapped = NULL;
    D3D12_RANGE readRange = { 0, (SIZE_T)totalSize };
    if (FAILED(ID3D12Resource_Map(rbBuf, 0, &readRange, &mapped)) || !mapped) {
        ID3D12Resource_Release(rbBuf);
        return 0;
    }

    uint8_t* dst = (uint8_t*)outRgbaBuffer;
    const uint8_t* src = (const uint8_t*)mapped;
    for (UINT i = 0; i < totalSize; i++) *(dst + i) = *(src + i);

    D3D12_RANGE emptyRange = { 0, 0 };
    ID3D12Resource_Unmap(rbBuf, 0, &emptyRange);
    ID3D12Resource_Release(rbBuf);
    return 1;
}
GDK_API void __stdcall D3D12Xs_ShutdownRenderer(void) {
    WaitForGpuIdle();
    if (g_fenceEvent) { CloseHandle(g_fenceEvent); g_fenceEvent = NULL; }
    if (g_fence)      { ID3D12Fence_Release(g_fence); g_fence = NULL; }
    if (g_cmdList)    { ID3D12GraphicsCommandList_Release(g_cmdList); g_cmdList = NULL; }
    if (g_cmdAlloc)   { ID3D12CommandAllocator_Release(g_cmdAlloc); g_cmdAlloc = NULL; }
    for (UINT i = 0; i < FRAME_COUNT; i++) {
        if (g_renderTargets[i]) { ID3D12Resource_Release(g_renderTargets[i]); g_renderTargets[i] = NULL; }
    }
    if (g_rtvHeap)    { ID3D12DescriptorHeap_Release(g_rtvHeap); g_rtvHeap = NULL; }
    if (g_swapChain)  { IDXGISwapChain3_Release(g_swapChain); g_swapChain = NULL; }
    if (g_cmdQueue)   { ID3D12CommandQueue_Release(g_cmdQueue); g_cmdQueue = NULL; }
}


typedef HRESULT (__stdcall *PFN_D3D12CreateDevice_Pc)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
typedef HRESULT (__stdcall *PFN_D3D12SerializeVerRootSig_Pc)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3DBlob**, ID3DBlob**);

GDK_API HRESULT __stdcall D3D12ConfigureVirtualMemoryX(uint64_t a, uint64_t b) {
    (void)a; (void)b; return 0;
}

HRESULT __stdcall D3D12SerializeVersionedRootSignature(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* pRootSig, ID3DBlob** ppBlob, ID3DBlob** ppErr) {
    HMODULE h = LoadLibraryW(L"d3d12.dll");
    if (h) {
        PFN_D3D12SerializeVerRootSig_Pc fn = (PFN_D3D12SerializeVerRootSig_Pc)GetProcAddress(h, "D3D12SerializeVersionedRootSignature");
        if (fn) return fn(pRootSig, ppBlob, ppErr);
    }
    return 0;
}

GDK_API HRESULT __stdcall D3D12XboxCreateDevice(void* pAdapter, const void* pParams, REFIID riid, void** ppDevice) {
    (void)pAdapter; (void)pParams; (void)riid;
    HMODULE h = LoadLibraryW(L"d3d12.dll");
    if (!h) return -2147467259;
    PFN_D3D12CreateDevice_Pc fn = (PFN_D3D12CreateDevice_Pc)GetProcAddress(h, "D3D12CreateDevice");
    if (!fn) return -2147467259;
    void* realDev = NULL;
    HRESULT hr = fn(NULL, D3D_FEATURE_LEVEL_12_0, &IID_ID3D12Device, &realDev);
    if (SUCCEEDED(hr) && realDev) {
        g_realDevice = realDev;
        if (ppDevice) *ppDevice = &g_wrappedDevice;
    }
    return hr;
}
