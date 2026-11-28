#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>

typedef void* (__stdcall *PFN_XMemVirtualAlloc)(void*, size_t, uint32_t, uint32_t, uint64_t);
typedef int   (__stdcall *PFN_XMemAllocatePhysicalPages)(size_t, size_t, uint32_t, uintptr_t*);
typedef int   (__stdcall *PFN_XMemMapPhysicalPages)(void*, size_t, uint32_t, uintptr_t);
typedef int   (__stdcall *PFN_XMemFreePhysicalPages)(uintptr_t, size_t);
typedef int   (__stdcall *PFN_XMemGetWorkingSetStatistics)(void*);

typedef struct WorkerCtx {
    int threadId;
    int iterations;
    int failed;
    PFN_XMemVirtualAlloc fnVirt;
    PFN_XMemAllocatePhysicalPages fnPhys;
    PFN_XMemMapPhysicalPages fnMap;
    PFN_XMemFreePhysicalPages fnFreePhys;
} WorkerCtx;

static DWORD WINAPI StressWorker(LPVOID param) {
    WorkerCtx* ctx = (WorkerCtx*)param;
    const size_t blk = 65536;

    for (int it = 0; it < ctx->iterations; it++) {
        uintptr_t phys = 0;
        if (!ctx->fnPhys(blk, 65536, 0, &phys) || !phys) {
            ctx->failed = 1;
            return 1;
        }
        void* virt = ctx->fnVirt(NULL, blk, MEM_RESERVE, PAGE_NOACCESS, 0);
        if (!virt || !ctx->fnMap(virt, blk, 0, phys)) {
            ctx->fnFreePhys(phys, blk);
            ctx->failed = 2;
            return 1;
        }

        uint32_t tag = ((uint32_t)ctx->threadId << 16) | (uint32_t)it;
        volatile uint32_t* pv = (volatile uint32_t*)virt;
        volatile uint32_t* pp = (volatile uint32_t*)phys;
        *pv = tag;
        if (*pp != tag) {
            UnmapViewOfFile(virt);
            ctx->fnFreePhys(phys, blk);
            ctx->failed = 3;
            return 1;
        }

        UnmapViewOfFile(virt);
        if (!ctx->fnFreePhys(phys, blk)) {
            ctx->failed = 4;
            return 1;
        }
    }
    return 0;
}

int main(void) {
    int exitCode = 1;
    HMODULE h = LoadLibraryW(L"C:/Jogos/GTA6-PC-Port/build/gdk/xmem.dll");
    if (!h) { printf("[FALHA] Nao carregou xmem.dll\n"); return 1; }

    PFN_XMemVirtualAlloc fnVirt          = (PFN_XMemVirtualAlloc)(void*)GetProcAddress(h, "XMemVirtualAlloc");
    PFN_XMemAllocatePhysicalPages fnPhys = (PFN_XMemAllocatePhysicalPages)(void*)GetProcAddress(h, "XMemAllocatePhysicalPages");
    PFN_XMemMapPhysicalPages fnMap       = (PFN_XMemMapPhysicalPages)(void*)GetProcAddress(h, "XMemMapPhysicalPages");
    PFN_XMemFreePhysicalPages fnFreePhys = (PFN_XMemFreePhysicalPages)(void*)GetProcAddress(h, "XMemFreePhysicalPages");
    PFN_XMemGetWorkingSetStatistics fnSt = (PFN_XMemGetWorkingSetStatistics)(void*)GetProcAddress(h, "XMemGetWorkingSetStatistics");

    if (!fnVirt || !fnPhys || !fnMap || !fnFreePhys || !fnSt) {
        printf("[FALHA] Simbolos ausentes em xmem.dll\n");
        FreeLibrary(h);
        return 1;
    }

    uint64_t* statsBefore = (uint64_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 16);
    uint64_t* statsAfter  = (uint64_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 16);
    const int numThreads = 8;
    const int iters = 64;
    HANDLE* threads = (HANDLE*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(HANDLE) * numThreads);
    WorkerCtx* ctxs = (WorkerCtx*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(WorkerCtx) * numThreads);

    if (!statsBefore || !statsAfter || !threads || !ctxs) goto cleanup;

    fnSt(statsBefore);

    for (int t = 0; t < numThreads; t++) {
        WorkerCtx* c = ctxs + t;
        c->threadId   = t + 1;
        c->iterations = iters;
        c->failed     = 0;
        c->fnVirt     = fnVirt;
        c->fnPhys     = fnPhys;
        c->fnMap      = fnMap;
        c->fnFreePhys = fnFreePhys;
        *(threads + t) = CreateThread(NULL, 0, StressWorker, c, 0, NULL);
        if (!*(threads + t)) {
            printf("[FALHA] CreateThread %d\n", t);
            goto cleanup;
        }
    }

    WaitForMultipleObjects((DWORD)numThreads, threads, TRUE, INFINITE);
    for (int t = 0; t < numThreads; t++) {
        CloseHandle(*(threads + t));
        WorkerCtx* c = ctxs + t;
        if (c->failed != 0) {
            printf("[FALHA] Thread %d falhou na etapa %d\n", t + 1, c->failed);
            goto cleanup;
        }
    }

    fnSt(statsAfter);
    if (*statsAfter != *statsBefore) {
        printf("[FALHA] Contabilidade vazou: antes=%llu depois=%llu\n",
            (unsigned long long)*statsBefore, (unsigned long long)*statsAfter);
        goto cleanup;
    }

    printf("[OK] Estresse concorrente aprovado (8 threads x 64 ciclos = 512 operacoes, contador final=%llu bytes)!\n",
        (unsigned long long)*statsAfter);
    exitCode = 0;

cleanup:
    if (ctxs) HeapFree(GetProcessHeap(), 0, ctxs);
    if (threads) HeapFree(GetProcessHeap(), 0, threads);
    if (statsAfter) HeapFree(GetProcessHeap(), 0, statsAfter);
    if (statsBefore) HeapFree(GetProcessHeap(), 0, statsBefore);
    FreeLibrary(h);
    return exitCode;
}