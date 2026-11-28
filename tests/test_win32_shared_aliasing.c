#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>

int main(void) {
    int exitCode = 1;
    const size_t sectionSize = 65536;
    HANDLE hSection = NULL;
    void* viewA = NULL;
    void* viewB = NULL;
    void* targetBase = NULL;

    // 1. Cria secao anonima paginada do Windows (64 KB)
    hSection = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)sectionSize, NULL);
    if (!hSection) {
        printf("[FALHA] CreateFileMappingW (erro=%lu)\n", GetLastError());
        goto cleanup;
    }

    // 2. Mapeia primeira visao virtual (viewA) e obtem segundo endereco virtual livre para viewB
    viewA = MapViewOfFile(hSection, FILE_MAP_ALL_ACCESS, 0, 0, sectionSize);
    if (!viewA) {
        printf("[FALHA] MapViewOfFile para viewA (erro=%lu)\n", GetLastError());
        goto cleanup;
    }

    targetBase = VirtualAlloc(NULL, sectionSize, MEM_RESERVE, PAGE_NOACCESS);
    if (!targetBase || targetBase == viewA) {
        printf("[FALHA] VirtualAlloc para escolher endereco distinto de viewA\n");
        goto cleanup;
    }
    if (!VirtualFree(targetBase, 0, MEM_RELEASE)) {
        printf("[FALHA] VirtualFree do placeholder\n");
        goto cleanup;
    }

    viewB = MapViewOfFileEx(hSection, FILE_MAP_ALL_ACCESS, 0, 0, sectionSize, targetBase);
    targetBase = NULL;
    if (!viewB || viewB == viewA) {
        printf("[FALHA] MapViewOfFileEx para viewB em endereco distinto (erro=%lu)\n", GetLastError());
        goto cleanup;
    }

    MEMORY_BASIC_INFORMATION mbiA, mbiB;
    if (VirtualQuery(viewA, &mbiA, sizeof(mbiA)) == 0 ||
        VirtualQuery(viewB, &mbiB, sizeof(mbiB)) == 0 ||
        mbiA.State != MEM_COMMIT || mbiA.Type != MEM_MAPPED ||
        mbiB.State != MEM_COMMIT || mbiB.Type != MEM_MAPPED) {
        printf("[FALHA] VirtualQuery nao confirmou MEM_COMMIT + MEM_MAPPED nas duas visoes\n");
        goto cleanup;
    }
    printf("[1/3 OK] Duas visoes virtuais distintas (%p != %p) confirmadas como MEM_COMMIT + MEM_MAPPED.\n", viewA, viewB);

    // 3. Compartilhamento bidirecional com dados sinteticos (viewA -> viewB e viewB -> viewA)
    const char payload[] = "SYNTHETIC_WIN32_SHARED_MEMORY_ALIASING_CHECK_52B!!";
    const size_t payloadLen = sizeof(payload); // 51 bytes incluindo '\0'

    volatile uint8_t* ptrA = (volatile uint8_t*)viewA;
    volatile uint8_t* ptrB = (volatile uint8_t*)viewB;

    for (size_t i = 0; i < payloadLen; i++) {
        *(ptrA + i) = (uint8_t)payload[i];
    }
    for (size_t i = 0; i < payloadLen; i++) {
        if (*(ptrB + i) != (uint8_t)payload[i]) {
            printf("[FALHA] Divergencia viewA -> viewB no byte %zu\n", i);
            goto cleanup;
        }
    }

    // Mutacao inversa: escreve em viewB e verifica imediatamente em viewA
    *(ptrB + 0) = (uint8_t)'X';
    *(ptrB + payloadLen - 2) = (uint8_t)'#';
    if (*(ptrA + 0) != (uint8_t)'X' || *(ptrA + payloadLen - 2) != (uint8_t)'#') {
        printf("[FALHA] Mutacao bidirecional viewB -> viewA nao refletiu\n");
        goto cleanup;
    }
    printf("[2/3 OK] Compartilhamento bidirecional comprovado nos dois sentidos (viewA <-> viewB).\n");

    // 4. Desmapeamento e verificacao de liberacao (MEM_FREE) via VirtualQuery
    void* oldA = viewA;
    void* oldB = viewB;
    if (!UnmapViewOfFile(viewA)) {
        printf("[FALHA] UnmapViewOfFile(viewA)\n");
        goto cleanup;
    }
    viewA = NULL;

    if (!UnmapViewOfFile(viewB)) {
        printf("[FALHA] UnmapViewOfFile(viewB)\n");
        goto cleanup;
    }
    viewB = NULL;

    MEMORY_BASIC_INFORMATION afterA, afterB;
    if (VirtualQuery(oldA, &afterA, sizeof(afterA)) == 0 || afterA.State != MEM_FREE ||
        VirtualQuery(oldB, &afterB, sizeof(afterB)) == 0 || afterB.State != MEM_FREE) {
        printf("[FALHA] VirtualQuery nao confirmou MEM_FREE apos UnmapViewOfFile\n");
        goto cleanup;
    }
    printf("[3/3 OK] Desmapeamento e estado MEM_FREE comprovados via VirtualQuery!\n");

    exitCode = 0;

cleanup:
    if (viewA) { UnmapViewOfFile(viewA); }
    if (viewB) { UnmapViewOfFile(viewB); }
    if (targetBase) { VirtualFree(targetBase, 0, MEM_RELEASE); }
    if (hSection) { CloseHandle(hSection); }
    return exitCode;
}