$ErrorActionPreference = "Stop"
$Clang = "C:\Program Files\LLVM\bin\clang.exe"
$Root  = "C:\Jogos\GTA6-PC-Port"
$Out   = "$Root\build\gdk"

$CFlags = @(
    "-target", "x86_64-pc-windows-msvc",
    "-O2", "-Wall", "-Wextra",
    "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
    "-mno-stack-arg-probe", "-Xclang", "-mno-stack-arg-probe",
    "-I$Root\gdk_layer\include"
)

$Modules = @(
    @{ Name = "mini_dbg";                   Src = "$Root\gdk_layer\core\mini_dbg.c";                      Def = "$Root\gdk_layer\core\mini_dbg.def" },
    @{ Name = "d3d12_xs";                   Src = "$Root\gdk_layer\core\d3d12_xs.c";                      Def = "$Root\gdk_layer\core\d3d12_xs.def" },
    @{ Name = "XCRDAPI";                    Src = "$Root\gdk_layer\core\XCRDAPI.c";                       Def = "$Root\gdk_layer\core\XCRDAPI.def" },
    @{ Name = "xmem";                       Src = "$Root\gdk_layer\core\xmem.c";                          Def = "$Root\gdk_layer\core\xmem.def" },
    @{ Name = "Bink2Scarlett";              Src = "$Root\gdk_layer\stubs\Bink2Scarlett.c";                Def = "$Root\gdk_layer\stubs\Bink2Scarlett.def" },
    @{ Name = "xg_xs";                      Src = "$Root\gdk_layer\stubs\xg_xs.c";                        Def = "$Root\gdk_layer\stubs\xg_xs.def" },
    @{ Name = "AcpHal";                     Src = "$Root\gdk_layer\stubs\AcpHal.c";                       Def = "$Root\gdk_layer\stubs\AcpHal.def" },
    @{ Name = "xapu";                       Src = "$Root\gdk_layer\stubs\xapu.c";                         Def = "$Root\gdk_layer\stubs\xapu.def" },
    @{ Name = "chad";                       Src = "$Root\gdk_layer\stubs\chad.c";                         Def = "$Root\gdk_layer\stubs\chad.def" },
    @{ Name = "XboxBvhBuilder";             Src = "$Root\gdk_layer\stubs\XboxBvhBuilder.c";               Def = "$Root\gdk_layer\stubs\XboxBvhBuilder.def" },
    @{ Name = "libHttpClient.GDK";          Src = "$Root\gdk_layer\stubs\libHttpClient.GDK.c";            Def = "$Root\gdk_layer\stubs\libHttpClient.GDK.def" },
    @{ Name = "amd_fidelityfx_loader_xbox"; Src = "$Root\gdk_layer\stubs\amd_fidelityfx_loader_xbox.c";   Def = "$Root\gdk_layer\stubs\amd_fidelityfx_loader_xbox.def" }
)

foreach ($m in $Modules) {
    $dllPath = "$Out\$($m.Name).dll"
    $libPath = "$Out\$($m.Name).lib"
    Write-Host "[LLVM] Compilando $($m.Name).dll..." -ForegroundColor Cyan
    & $Clang @CFlags $m.Src -fuse-ld=lld "-Wl,/DLL" "-Wl,/NOENTRY" "-Wl,/NODEFAULTLIB" "-Wl,/DEF:$($m.Def)" "-Wl,/IMPLIB:$libPath" -lkernel32 -ldxguid -o $dllPath
    if ($LASTEXITCODE -ne 0) { throw "Falha ao compilar $($m.Name).dll" }
}
Write-Host "[OK] 12 DLLs compiladas em $Out" -ForegroundColor Green

