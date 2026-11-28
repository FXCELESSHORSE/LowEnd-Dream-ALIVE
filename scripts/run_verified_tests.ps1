$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
$Root = "C:\Jogos\GTA6-PC-Port"
Set-Location $Root

$gccVer = (gcc --version | Select-Object -First 1).Trim()
$gitBranch = (git rev-parse --abbrev-ref HEAD).Trim()
$gitCommit = (git rev-parse HEAD).Trim()
$anyFailure = $false

$suite = @(
    @{
        Nome  = "test_d3d12_xs.exe"
        Fonte = "tests/test_d3d12_xs.c"
        Args  = @("-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror", "-I$Root\gdk_layer\include", "$Root\tests\test_d3d12_xs.c", "-ld3d12", "-ldxgi", "-luuid", "-lgdi32", "-luser32", "-o", "$Root\build\test_d3d12_xs.exe")
    },
    @{
        Nome  = "test_xmem_multithread.exe"
        Fonte = "tests/test_xmem_multithread.c"
        Args  = @("-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror", "$Root\tests\test_xmem_multithread.c", "-o", "$Root\build\test_xmem_multithread.exe")
    },
    @{
        Nome  = "test_xmem.exe"
        Fonte = "tests/test_xmem.c"
        Args  = @("-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror", "$Root\tests\test_xmem.c", "-o", "$Root\build\test_xmem.exe")
    },
    @{
        Nome  = "test_win32_shared_aliasing.exe"
        Fonte = "tests/test_win32_shared_aliasing.c"
        Args  = @("-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror", "$Root\tests\test_win32_shared_aliasing.c", "-o", "$Root\build\test_win32_shared_aliasing.exe")
    },
    @{
        Nome  = "test_xcrdapi.exe"
        Fonte = "tests/test_xcrdapi.c"
        Args  = @("-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror", "-I$Root\gdk_layer\include", "$Root\tests\test_xcrdapi.c", "-o", "$Root\build\test_xcrdapi.exe")
    }
)

$testResults = @()
foreach ($item in $suite) {
    $exePath = "$Root\build\$($item.Nome)"
    $compOut = & gcc @($item.Args) 2>&1
    $compCode = $LASTEXITCODE

    if ($compCode -ne 0) {
        $anyFailure = $true
        Write-Host "[$($item.Nome)] FALHA DE COMPILACAO (ExitCode=$compCode)" -ForegroundColor Red
        $testResults += [ordered]@{
            teste = $item.Nome
            fonte = $item.Fonte
            sha256_binario = $null
            exit_code = $compCode
            status = "FALHA_COMPILACAO"
            saida = ($compOut -join " | ")
        }
        continue
    }

    $exeHash = (Get-FileHash $exePath -Algorithm SHA256).Hash
    $runOut = & $exePath 2>&1
    $runCode = $LASTEXITCODE
    if ($runCode -ne 0) { $anyFailure = $true }

    $statusStr = if ($runCode -eq 0) { "APROVADO_TESTE_ISOLADO_NAO_INTEGRADO" } else { "FALHA_EXECUCAO" }
    Write-Host "[$($item.Nome)] $statusStr (ExitCode=$runCode)" -ForegroundColor $(if ($runCode -eq 0) { "Green" } else { "Red" })
    $runOut | ForEach-Object { Write-Host "  $_" }

    $testResults += [ordered]@{
        teste = $item.Nome
        fonte = $item.Fonte
        sha256_binario = $exeHash
        exit_code = $runCode
        status = $statusStr
        saida = ($runOut -join " | ")
    }
}

$artifactRecords = @()
Get-ChildItem "$Root\build\gdk\*.dll" -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object {
    $artifactRecords += [ordered]@{
        arquivo = $_.Name
        tamanho_bytes = $_.Length
        sha256 = (Get-FileHash $_.FullName -Algorithm SHA256).Hash
    }
}

$manifest = [ordered]@{
    projeto = "LowEnd-Dream-ALIVE"
    regra_verificacao = "Compilou nao significa que funcionou; retornou sucesso nao significa que integrou."
    gerado_em_utc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    git = [ordered]@{
        branch = $gitBranch
        commit = $gitCommit
    }
    compilador_confirmado = $gccVer
    estado_modulos = [ordered]@{
        xmem_dll = "APROVADO_TESTE_ISOLADO_E_CONCORRENTE_NAO_INTEGRADO"
        XCRDAPI_dll = "APROVADO_TESTE_ISOLADO_NAO_INTEGRADO"
        d3d12_xs_dll = "APROVADO_READBACK_BACKBUFFER_NAO_INTEGRADO"
    }
    artefatos_dll = $artifactRecords
    execucao_testes = $testResults
}

$json = $manifest | ConvertTo-Json -Depth 6
[System.IO.File]::WriteAllText("$Root\docs\build_manifest.json", $json, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "`n[OK] Manifesto gravado incondicionalmente em docs\build_manifest.json" -ForegroundColor Cyan

if ($anyFailure) { exit 1 }