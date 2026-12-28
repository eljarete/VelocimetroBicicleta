<#
.SYNOPSIS
    Genera el fichero ZIP final de entrega para Aula Global (Grupo B).
.DESCRIPTION
    Reune documentacion, ejecutables (.elf, .bin, .hex) y codigo fuente limpio
    (sin carpetas build/), e incluye automaticamente cualquier PDF, PPTX o MP4
    colocado en docs/entregables/.
#>

$ErrorActionPreference = "Stop"

$Root    = Split-Path -Parent $PSScriptRoot
$ZipPath = Join-Path $Root "Entrega_GrupoB_VelocimetroBicicleta.zip"
$TmpDir  = Join-Path $Root ".entrega_tmp"

Write-Host "=== Empaquetando entrega Grupo B — Velocimetro de Bicicleta ===" -ForegroundColor Cyan

# Localizar CMake y Ninja instalados por la extension STM32Cube si hace falta compilar
$CmakeBin = Join-Path $env:LOCALAPPDATA "stm32cube\bundles\cmake\4.4.3+st.1\bin"
$NinjaBin = Join-Path $env:LOCALAPPDATA "stm32cube\bundles\ninja\1.13.2+st.1\bin"
if ((Test-Path $CmakeBin) -and ($env:PATH -notlike "*$CmakeBin*")) {
    $env:PATH = "$CmakeBin;$NinjaBin;$env:PATH"
}

foreach ($preset in @("Release", "Debug")) {
    $elf = Join-Path $Root "firmware\build\$preset\VelocimetroBicicleta.elf"
    if (-not (Test-Path $elf)) {
        Write-Host "Compilando preset '$preset' (no encontrado en build/$preset)..." -ForegroundColor Yellow
        Push-Location (Join-Path $Root "firmware")
        try {
            cmake --preset $preset | Out-Host
            cmake --build --preset $preset | Out-Host
        } finally {
            Pop-Location
        }
    }
}

# Limpiar staging anterior
if (Test-Path $TmpDir) {
    Remove-Item -Recurse -Force $TmpDir
}
if (Test-Path $ZipPath) {
    Remove-Item -Force $ZipPath
}

$DocsOut   = New-Item -ItemType Directory -Force -Path (Join-Path $TmpDir "documentacion")
$ExecOut   = New-Item -ItemType Directory -Force -Path (Join-Path $TmpDir "ejecutables")
$CodeOut   = New-Item -ItemType Directory -Force -Path (Join-Path $TmpDir "codigo")

# 1. Documentacion tecnica
foreach ($doc in @(
    "docs\MEMORIA_ENTREGA.md",
    "docs\ESTRATEGIA_Y_REQUERIMIENTOS.md",
    "docs\PRUEBAS_Y_VALIDACION.md",
    "docs\PRESENTACION_5MIN.md"
)) {
    $src = Join-Path $Root $doc
    if (Test-Path $src) {
        Copy-Item $src $DocsOut.FullName -Force
    }
}

# Anadir PDF/PPTX/MP4 opcionales de docs/entregables/
$EntregablesDir = Join-Path $Root "docs\entregables"
$HasSlides = $false
$HasVideo  = $false
if (Test-Path $EntregablesDir) {
    $EvidOut = New-Item -ItemType Directory -Force -Path (Join-Path $TmpDir "evidencias_y_presentacion")
    Get-ChildItem $EntregablesDir -File | ForEach-Object {
        Copy-Item $_.FullName $EvidOut.FullName -Force
        if ($_.Extension -match "\.(pdf|pptx|ppt|odp)$") { $HasSlides = $true }
        if ($_.Extension -match "\.(mp4|mov|webm|mkv)$") { $HasVideo  = $true }
    }
}

# 2. Ejecutables (Release y Debug)
foreach ($preset in @("Release", "Debug")) {
    $pOut = New-Item -ItemType Directory -Force -Path (Join-Path $ExecOut.FullName $preset)
    foreach ($ext in @("elf", "bin", "hex", "map")) {
        $f = Join-Path $Root "firmware\build\$preset\VelocimetroBicicleta.$ext"
        if (Test-Path $f) {
            Copy-Item $f $pOut.FullName -Force
        }
    }
}

# 3. Codigo fuente limpio (sin build/)
$FwOut = New-Item -ItemType Directory -Force -Path (Join-Path $CodeOut.FullName "firmware")
Get-ChildItem (Join-Path $Root "firmware") -Force | Where-Object { $_.Name -ne "build" } | ForEach-Object {
    Copy-Item $_.FullName $FwOut.FullName -Recurse -Force
}

Copy-Item (Join-Path $Root "client") (Join-Path $CodeOut.FullName "client") -Recurse -Force
Copy-Item (Join-Path $Root ".vscode") (Join-Path $CodeOut.FullName ".vscode") -Recurse -Force
Copy-Item (Join-Path $Root "README.md") (Join-Path $CodeOut.FullName "README.md") -Force

# 4. Generar ZIP
Compress-Archive -Path (Join-Path $TmpDir "*") -DestinationPath $ZipPath -CompressionLevel Optimal
Remove-Item -Recurse -Force $TmpDir

$zipSizeKB = [math]::Round((Get-Item $ZipPath).Length / 1KB, 1)
Write-Host ""
Write-Host "ZIP generado correctamente: $ZipPath ($zipSizeKB KB)" -ForegroundColor Green
Write-Host ""
Write-Host "=== Checklist Aula Global ===" -ForegroundColor Cyan
Write-Host " [OK] Documento tecnico + guia de instalacion (documentacion/MEMORIA_ENTREGA.md)"
Write-Host " [OK] Codigo fuente completo (codigo/firmware, codigo/client, codigo/.vscode)"
Write-Host " [OK] Ejecutables Release y Debug (ejecutables/*.elf, .bin, .hex)"
if ($HasVideo) {
    Write-Host " [OK] Video de evidencia incluido desde docs/entregables/" -ForegroundColor Green
} else {
    Write-Host " [PENDIENTE] Coloca el video (< 1 min) en docs/entregables/ y vuelve a ejecutar este script." -ForegroundColor Yellow
}
if ($HasSlides) {
    Write-Host " [OK] Presentacion incluida desde docs/entregables/" -ForegroundColor Green
} else {
    Write-Host " [PENDIENTE] Coloca la presentacion (.pdf/.pptx) en docs/entregables/ y vuelve a ejecutar este script." -ForegroundColor Yellow
}
