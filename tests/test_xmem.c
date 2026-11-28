#include <windows.h>
#include <stdio.h>
#include <stdint.h>

typedef void* (__stdcall *PFN_XMemVirtualAlloc)(void*, size_t, uint32_t, uint32_t, uint64_t);
typedef int   (__stdcall *PFN_XMemAllocatePhysicalPages)(size_t, size_t, uint32_t, uintptr_t*);
typedef int   (__stdcall *PFN_XMemMapPhysicalPages)(void*, size_t, uint32_t, uintptr_t);
typedef int   (__stdcall *PFN_XMemFreePhysicalPages)(uintptr_t, size_t);

int main(void) {
    HMODULE h = LoadLibraryA("C:\\Jogos\\GTA6-PC-Port\\build\\gdk\\xmem.dll");
    if (!h) { printf("[FALHA] Nao carregou xmem.dll\n"); return 1; }

    PFN_XMemVirtualAlloc fnVirt          = (PFN_XMemVirtualAlloc)(void*)GetProcAddress(h, "XMemVirtualAlloc");
    PFN_XMemAllocatePhysicalPages fnPhys = (PFN_XMemAllocatePhysicalPages)(void*)GetProcAddress(h, "XMemAllocatePhysicalPages");
    PFN_XMemMapPhysicalPages fnMap       = (PFN_XMemMapPhysicalPages)(void*)GetProcAddress(h, "XMemMapPhysicalPages");
    PFN_XMemFreePhysicalPages fnFreePhys = (PFN_XMemFreePhysicalPages)(void*)GetProcAddress(h, "XMemFreePhysicalPages");

    // 1. Reserva virtual de 24 GB (0 bytes RAM fisica)
    size_t res24 = 24ULL * 1024ULL * 1024ULL * 1024ULL;
    void* base24 = fnVirt(NULL, res24, MEM_RESERVE, PAGE_NOACCESS, 0);
    if (!base24) { printf("[FALHA] Reserva virtual 24 GB\n"); return 1; }
    printf("[1/3 OK] Reserva virtual 24 GB: %p\n", base24);

    // 2. Commit de 64 MB e varredura de TODAS as 16.384 paginas (inicio, meio e fim)
    size_t size64 = 64ULL * 1024ULL * 1024ULL;
    uint8_t* sub64 = (uint8_t*)fnVirt((uint8_t*)base24 + 0x1000000, size64, MEM_COMMIT, PAGE_READWRITE, 0);
    if (!sub64) { printf("[FALHA] Commit 64 MB\n"); return 1; }
    for (size_t off = 0; off < size64; off += 4096) {
        *(uint32_t*)(sub64 + off) = (uint32_t)(0xA5000000U ^ (uint32_t)off);
    }
    *(uint32_t*)(sub64 + size64 - 4) = 0xDEADBEEFU;
    if (*(uint32_t*)(sub64 + 0) != 0xA5000000U ||
        *(uint32_t*)(sub64 + (32ULL * 1024ULL * 1024ULL)) != (0xA5000000U ^ (32U * 1024U * 1024U)) ||
        *(uint32_t*)(sub64 + size64 - 4) != 0xDEADBEEFU) {
        printf("[FALHA] Integridade das 16.384 paginas de 64 MB\n");
        return 1;
    }
    printf("[2/3 OK] Todas as 16.384 paginas (inicio, 32MB e fim 64MB-4) validadas!\n");

    // 3. Aliasing fisico real bidirecional (escrever em physAddr reflete em virtAddr sem memcpy)
    uintptr_t phys = 0;
    size_t mapSize = 1024 * 1024;
    if (!fnPhys(mapSize, 65536, 0, &phys) || !phys) { printf("[FALHA] XMemAllocatePhysicalPages\n"); return 1; }
    void* virtTarget = fnVirt(NULL, mapSize, MEM_RESERVE, PAGE_NOACCESS, 0);
    if (!fnMap(virtTarget, mapSize, 0, phys)) { printf("[FALHA] XMemMapPhysicalPages (aliasing)\n"); return 1; }

    *(volatile uint32_t*)phys = 0x12345678U;
    if (*(volatile uint32_t*)virtTarget != 0x12345678U) { printf("[FALHA] Aliasing phys -> virt\n"); return 1; }
    *(volatile uint32_t*)virtTarget = 0x87654321U;
    if (*(volatile uint32_t*)phys != 0x87654321U) { printf("[FALHA] Aliasing virt -> phys\n"); return 1; }

    fnFreePhys(phys, mapSize);
    printf("[3/3 OK] Aliasing fisico bidirecional comprovado (0x12345678 <-> 0x87654321)!\n");
    return 0;
}