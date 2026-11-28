$ErrorActionPreference = "Stop"
$Root   = "C:\Jogos\GTA6-PC-Port"
$Msys   = "C:\msys64\ucrt64"
$Gxx    = "$Msys\bin\g++.exe"
$OutExe = "$Root\build\clear_frame_gdk.exe"

Write-Host "[BUILD] Compilando clear_frame_gdk.exe (100% Nativo Win32 + D3D12, Zero Vulkan)..." -ForegroundColor Cyan
& $Gxx -std=c++20 -O2 -I"$Root\gdk_layer\include" -I"$Msys\include" "$Root\gdk_host\gdk_host.cpp" -ld3d12 -ldxgi -luuid -lgdi32 -luser32 -o $OutExe
if ($LASTEXITCODE -ne 0) { throw "Falha ao linkar clear_frame_gdk.exe" }
Write-Host "[OK] Executavel nativo D3D12 gerado: $OutExe" -ForegroundColor Green
