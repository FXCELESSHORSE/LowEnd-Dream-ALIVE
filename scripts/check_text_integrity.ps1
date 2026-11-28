$ErrorActionPreference = "Stop"

$Root = "C:\Jogos\GTA6-PC-Port"
Set-Location $Root

$extensions = @(
    ".md", ".c", ".h", ".cpp", ".hpp",
    ".ps1", ".json", ".def"
)

$strictUtf8 = New-Object System.Text.UTF8Encoding($false, $true)
$invalidControls = @()
$invalidUtf8 = @()

Write-Host "=== AUDITORIA DE INTEGRIDADE DE TEXTO ===" -ForegroundColor Cyan

$files = & git ls-files --cached --others --exclude-standard

if ($LASTEXITCODE -ne 0) {
    throw "Nao foi possivel listar os arquivos do Git."
}

foreach ($relativePath in $files) {
    $fullPath = Join-Path $Root $relativePath

    if (-not (Test-Path -LiteralPath $fullPath -PathType Leaf)) {
        continue
    }

    $extension = [IO.Path]::GetExtension($fullPath).ToLowerInvariant()

    if ($extensions -notcontains $extension) {
        continue
    }

    $bytes = [IO.File]::ReadAllBytes($fullPath)
    $badCount = 0

    # Permite TAB, LF e CR.
    # Rejeita os demais controles ASCII.
    foreach ($byte in $bytes) {
        if (
            ($byte -le 0x08) -or
            ($byte -eq 0x0B) -or
            ($byte -eq 0x0C) -or
            (($byte -ge 0x0E) -and ($byte -le 0x1F))
        ) {
            $badCount++
        }
    }

    if ($badCount -gt 0) {
        $invalidControls += "$relativePath ($badCount ocorrencias)"
    }

    # Decodificacao UTF-8 estrita.
    try {
        [void]$strictUtf8.GetString($bytes)
    }
    catch [System.Text.DecoderFallbackException] {
        $invalidUtf8 += $relativePath
    }
}

$integrityStatus = "APROVADO"

if ($invalidControls.Count -gt 0 -or $invalidUtf8.Count -gt 0) {
    $integrityStatus = "FALHA_INTEGRIDADE_TEXTO"
}

Write-Host "Arquivos com caracteres de controle invalidos: $($invalidControls.Count)"
Write-Host "Arquivos com UTF-8 invalido: $($invalidUtf8.Count)"

if ($invalidControls.Count -gt 0) {
    $invalidControls | ForEach-Object {
        Write-Host "[CONTROLE] $_" -ForegroundColor Red
    }
}

if ($invalidUtf8.Count -gt 0) {
    $invalidUtf8 | ForEach-Object {
        Write-Host "[UTF8] $_" -ForegroundColor Red
    }
}

# Registrar resultado no manifesto existente.
$manifestPath = "$Root\docs\build_manifest.json"

if (Test-Path $manifestPath) {
    $manifest = Get-Content -LiteralPath $manifestPath -Raw -Encoding UTF8 |
        ConvertFrom-Json
}
else {
    $manifest = [PSCustomObject]@{
        projeto = "LowEnd-Dream-ALIVE"
    }
}

$integrityRecord = [ordered]@{
    status = $integrityStatus
    data_utc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    arquivos_analisados = $files.Count
    extensoes_analisadas = $extensions
    arquivos_com_controles_invalidos = $invalidControls
    arquivos_com_utf8_invalido = $invalidUtf8
}

$manifest | Add-Member `
    -MemberType NoteProperty `
    -Name "integridade_arquivos_texto" `
    -Value $integrityRecord `
    -Force

$json = $manifest | ConvertTo-Json -Depth 12

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)

[IO.File]::WriteAllText(
    $manifestPath,
    $json,
    $utf8NoBom
)

Write-Host "`nResultado: $integrityStatus" -ForegroundColor $(if ($integrityStatus -eq "APROVADO") { "Green" } else { "Red" })

if ($integrityStatus -ne "APROVADO") {
    exit 1
}