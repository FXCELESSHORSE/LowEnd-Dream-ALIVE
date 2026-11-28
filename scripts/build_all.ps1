$ErrorActionPreference = "Stop"
$Root = "C:\Jogos\GTA6-PC-Port"

Write-Host "=== [1/3] Compilando alvos CMake/Ninja em build\ ===" -ForegroundColor Yellow
cmake --build "$Root\build"
if ($LASTEXITCODE -ne 0) { throw "Falha no CMake/Ninja" }

Write-Host "`n=== [2/3] Compilando 12 DLLs GDK via LLVM (/NOENTRY, sem CRT) ===" -ForegroundColor Yellow
powershell -ExecutionPolicy Bypass -File "$Root\scripts\build_gdk_layer.ps1"

Write-Host "`n=== [3/3] Compilando executavel integrado clear_frame_gdk.exe ===" -ForegroundColor Yellow
powershell -ExecutionPolicy Bypass -File "$Root\scripts\build_gdk_host.ps1"

Write-Host "`n[SUCESSO TOTAL] Pipeline completo compilado sem tocar em src\!" -ForegroundColor Green
