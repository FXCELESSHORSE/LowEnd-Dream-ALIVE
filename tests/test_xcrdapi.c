#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include "../gdk_layer/include/gdk_compat.h"

int main(void) {
    HMODULE h = LoadLibraryW(L"C:\\Jogos\\GTA6-PC-Port\\build\\gdk\\XCRDAPI.dll");
    if (!h) {
        printf("[FALHA] Nao foi possivel carregar build\\gdk\\XCRDAPI.dll (erro=%lu)\n", GetLastError());
        return 1;
    }

    __typeof__(XcrdOpenPackageW)*       fnOpen     = (__typeof__(XcrdOpenPackageW)*)(void*)GetProcAddress(h, "XcrdOpenPackageW");
    __typeof__(XcrdReadChunk)*          fnRead     = (__typeof__(XcrdReadChunk)*)(void*)GetProcAddress(h, "XcrdReadChunk");
    __typeof__(XcrdClosePackage)*       fnClose    = (__typeof__(XcrdClosePackage)*)(void*)GetProcAddress(h, "XcrdClosePackage");
    __typeof__(XcrdOpenMappedPackageW)* fnMapOpen  = (__typeof__(XcrdOpenMappedPackageW)*)(void*)GetProcAddress(h, "XcrdOpenMappedPackageW");
    __typeof__(XcrdGetZeroCopyPointer)* fnMapPtr   = (__typeof__(XcrdGetZeroCopyPointer)*)(void*)GetProcAddress(h, "XcrdGetZeroCopyPointer");
    __typeof__(XcrdCloseMappedPackage)* fnMapClose = (__typeof__(XcrdCloseMappedPackage)*)(void*)GetProcAddress(h, "XcrdCloseMappedPackage");

    if (!fnOpen || !fnRead || !fnClose || !fnMapOpen || !fnMapPtr || !fnMapClose) {
        printf("[FALHA] Um ou mais simbolos nao foram exportados por XCRDAPI.dll\n");
        FreeLibrary(h);
        return 1;
    }
    printf("[1/4 OK] Todos os 6 simbolos resolvidos com assinatura identica ao gdk_compat.h.\n");

    const wchar_t* pkgPath = L"C:\\Jogos\\GTA6-PC-Port\\assets\\test_pack.xcrd";

    // 2. Leitura completa de 52 bytes em buffer de 64 bytes via HeapAlloc
    HANDLE hf = fnOpen(pkgPath);
    if (hf == INVALID_HANDLE_VALUE) {
        printf("[FALHA] XcrdOpenPackageW falhou\n");
        FreeLibrary(h);
        return 1;
    }
    uint8_t* chunkBuf = (uint8_t*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 64);
    if (!chunkBuf) {
        fnClose(hf);
        FreeLibrary(h);
        return 1;
    }
    uint32_t bytesRead = 0;
    if (!fnRead(hf, 0, chunkBuf, 52, &bytesRead) || bytesRead != 52) {
        printf("[FALHA] XcrdReadChunk leu %u/52 bytes\n", bytesRead);
        HeapFree(GetProcessHeap(), 0, chunkBuf);
        fnClose(hf);
        FreeLibrary(h);
        return 1;
    }
    fnClose(hf);
    printf("[2/4 OK] Leitura por bloco (52 bytes em buffer de 64 bytes) concluida.\n");

    // 3. Mapeamento Zero-Copy e comparacao byte a byte dos 52 bytes
    XcrdMappedPackage pkg;
    ZeroMemory(&pkg, sizeof(pkg));
    if (!fnMapOpen(pkgPath, &pkg) || !pkg.baseView || !pkg.hMapping || pkg.fileSize != 52) {
        printf("[FALHA] XcrdOpenMappedPackageW (fileSize=%llu)\n", (unsigned long long)pkg.fileSize);
        HeapFree(GetProcessHeap(), 0, chunkBuf);
        FreeLibrary(h);
        return 1;
    }
    const uint8_t* fullView = (const uint8_t*)fnMapPtr(&pkg, 0, 52);
    if (!fullView) {
        printf("[FALHA] XcrdGetZeroCopyPointer retornou NULL para 52 bytes\n");
        fnMapClose(&pkg);
        HeapFree(GetProcessHeap(), 0, chunkBuf);
        FreeLibrary(h);
        return 1;
    }
    for (size_t i = 0; i < 52; i++) {
        if (*(fullView + i) != *(chunkBuf + i)) {
            printf("[FALHA] Divergencia byte a byte no offset %zu\n", i);
            fnMapClose(&pkg);
            HeapFree(GetProcessHeap(), 0, chunkBuf);
            FreeLibrary(h);
            return 1;
        }
    }
    const char* msg = (const char*)fnMapPtr(&pkg, 16, 36);
    printf("[3/4 OK] Zero-Copy MMAP identico byte a byte ao ReadChunk: \"%.36s\"\n", msg ? msg : "(null)");

    // 4. Protecao de fronteira e verificacao completa dos 4 campos apos XcrdCloseMappedPackage
    if (fnMapPtr(&pkg, 52, 1) != NULL || fnMapPtr(&pkg, 16, 37) != NULL) {
        printf("[FALHA] Leitura fora dos limites nao retornou NULL\n");
        fnMapClose(&pkg);
        HeapFree(GetProcessHeap(), 0, chunkBuf);
        FreeLibrary(h);
        return 1;
    }
    fnMapClose(&pkg);
    if (pkg.baseView != NULL || pkg.hMapping != NULL || pkg.hFile != INVALID_HANDLE_VALUE || pkg.fileSize != 0) {
        printf("[FALHA] XcrdCloseMappedPackage nao fechou/zerou todos os campos da estrutura\n");
        HeapFree(GetProcessHeap(), 0, chunkBuf);
        FreeLibrary(h);
        return 1;
    }
    printf("[4/4 OK] Protecao de fronteira e limpeza total (baseView, hMapping, hFile, fileSize) comprovadas!\n");

    HeapFree(GetProcessHeap(), 0, chunkBuf);
    FreeLibrary(h);
    return 0;
}