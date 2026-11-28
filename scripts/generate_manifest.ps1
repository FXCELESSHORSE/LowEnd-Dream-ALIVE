$ErrorActionPreference = "Stop"
$env:Path = "C:\msys64\ucrt64\bin;C:\Program Files\LLVM\bin;$env:Path"
$Root = "C:\Jogos\GTA6-PC-Port"
Set-Location $Root

$gitCommit = (git rev-parse HEAD).Trim()
$gitBranch = (git rev-parse --abbrev-ref HEAD).Trim()
$gccVer    = (gcc --version | Select-Object -First 1).Trim()
$clangVer  = (clang --version | Select-Object -First 1).Trim()

$dllRecords = @()
Get-ChildItem "$Root\build\gdk\*.dll" | Sort-Object Name | ForEach-Object {
    $hash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash
    $dllRecords += [ordered]@{
        arquivo = $_.Name
        tamanho_bytes = $_.Length
        sha256 = $hash
    }
}

$testResults = @()
foreach ($tName in @("test_xmem.exe", "test_xcrdapi.exe")) {
    $tPath = "$Root\build\$tName"
    if (Test-Path $tPath) {
        $out = & $tPath 2>&1
        $code = $LASTEXITCODE
        $testResults += [ordered]@{
            teste = $tName
            exit_code = $code
            status = if ($code -eq 0) { "APROVADO" } else { "FALHA" }
            saida = ($out -join " | ")
        }
    }
}

$manifest = [ordered]@{
    projeto = "LowEnd-Dream-ALIVE"
    gerado_em_utc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    git = [ordered]@{
        branch = $gitBranch
        commit = $gitCommit
    }
    compiladores = [ordered]@{
        gcc = $gccVer
        clang = $clangVer
    }
    estado_modulos = [ordered]@{
        xmem_dll = "aprovado_teste_isolado"
        XCRDAPI_dll = "aprovado_teste_isolado"
        d3d12_xs_dll = "pendente_readback_instrumentado"
    }
    artefatos_dll = $dllRecords
    execucao_testes = $testResults
}

$json = $manifest | ConvertTo-Json -Depth 5
[System.IO.File]::WriteAllText("$Root\docs\build_manifest.json", $json, [System.Text.Encoding]::UTF8)
Write-Host "[OK] Manifesto gerado em docs\build_manifest.json" -ForegroundColor Green
Get-Content "$Root\docs\build_manifest.json"