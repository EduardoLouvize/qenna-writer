# Compila Qenna Writer em Release no Windows e empacota como ZIP portatil (sem instalador).
#
# Uso:   .\tool\build-windows-portable.ps1
#        .\tool\build-windows-portable.ps1 -QtDir "C:\Qt\6.8.3\mingw_64" -MingwDir "C:\Qt\Tools\mingw1310_64"
#
# Saida: qenna-writer-<versao>-windows-x64-portable.zip na raiz do repo,
#        contendo qenna-writer.exe + DLLs Qt/MinGW + plugins + assets de runtime.
[CmdletBinding()]
param(
    [string]$QtDir = 'C:\Qt\6.8.3\mingw_64',
    [string]$MingwDir = 'C:\Qt\Tools\mingw1310_64',
    [string]$BuildDir = 'build-portable'
)

$ErrorActionPreference = 'Stop'

$Root = Resolve-Path (Join-Path $PSScriptRoot '..')
Set-Location $Root

$qtBin = Join-Path $QtDir 'bin'
$mingwBin = Join-Path $MingwDir 'bin'

if (-not (Test-Path (Join-Path $qtBin 'qt-cmake.bat'))) {
    throw "qt-cmake.bat nao encontrado em $qtBin. Informe -QtDir com o caminho do kit Qt MinGW 64-bit."
}
if (-not (Test-Path (Join-Path $mingwBin 'g++.exe'))) {
    throw "g++.exe nao encontrado em $mingwBin. Informe -MingwDir com o caminho do MinGW 64-bit."
}

$extraTools = @($qtBin, $mingwBin)
foreach ($candidate in @('C:\Qt\Tools\Ninja', 'C:\Qt\Tools\CMake_64\bin')) {
    if (Test-Path $candidate) { $extraTools += $candidate }
}
$env:PATH = ($extraTools -join ';') + ';' + $env:PATH

if (-not (Test-Path 'third_party\hunspell\src\hunspell\hunspell.cxx')) {
    Write-Host '==> Clonando Hunspell v1.7.2 em third_party\hunspell'
    git clone --depth 1 --branch v1.7.2 https://github.com/hunspell/hunspell.git third_party/hunspell
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host '==> Configurando CMake (Release)'
& (Join-Path $qtBin 'qt-cmake.bat') -G Ninja -S . -B $BuildDir -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host '==> Compilando qenna-writer'
cmake --build $BuildDir --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$exeSrc = Join-Path $BuildDir 'qenna-writer.exe'
if (-not (Test-Path $exeSrc)) {
    throw "Executavel nao encontrado apos o build: $exeSrc"
}

$distDir = Join-Path $Root 'dist\qenna-writer'
if (Test-Path $distDir) { Remove-Item -Recurse -Force $distDir }
New-Item -ItemType Directory -Path $distDir | Out-Null

Copy-Item -Path $exeSrc -Destination $distDir -Force

foreach ($dir in @('logo', 'fonts', 'spell', 'theme-images', 'thesaurus', 'ambience-sounds', 'texttospeech')) {
    $src = Join-Path $BuildDir $dir
    if (Test-Path $src) {
        Copy-Item -Path $src -Destination (Join-Path $distDir $dir) -Recurse -Force
    }
}

Write-Host '==> Coletando dependencias Qt via windeployqt'
& (Join-Path $qtBin 'windeployqt.exe') --release --compiler-runtime --no-translations --dir $distDir (Join-Path $distDir 'qenna-writer.exe')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$ttsDll = Join-Path $qtBin 'Qt6TextToSpeech.dll'
if ((Test-Path $ttsDll) -and (-not (Test-Path (Join-Path $distDir 'Qt6TextToSpeech.dll')))) {
    Copy-Item -Path $ttsDll -Destination $distDir -Force
}
$sapiSrc = Join-Path $QtDir 'plugins\texttospeech\qtexttospeech_sapi.dll'
$sapiDstDir = Join-Path $distDir 'texttospeech'
if ((Test-Path $sapiSrc) -and (-not (Test-Path (Join-Path $sapiDstDir 'qtexttospeech_sapi.dll')))) {
    New-Item -ItemType Directory -Path $sapiDstDir -Force | Out-Null
    Copy-Item -Path $sapiSrc -Destination $sapiDstDir -Force
}

foreach ($dll in @('libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll')) {
    if (-not (Test-Path (Join-Path $distDir $dll))) {
        $src = Join-Path $mingwBin $dll
        if (Test-Path $src) {
            Copy-Item -Path $src -Destination $distDir -Force
        }
    }
}

$objdump = Join-Path $mingwBin 'objdump.exe'
if (Test-Path $objdump) {
    $imports = & $objdump -p (Join-Path $distDir 'qenna-writer.exe') | Select-String 'DLL Name:\s*(.+\.dll)'
    foreach ($m in $imports) {
        $dllName = $m.Matches[0].Groups[1].Value.Trim()
        if (-not (Test-Path (Join-Path $distDir $dllName))) {
            foreach ($searchDir in @($qtBin, $mingwBin)) {
                $candidate = Join-Path $searchDir $dllName
                if (Test-Path $candidate) {
                    Copy-Item -Path $candidate -Destination $distDir -Force
                    break
                }
            }
        }
    }
}

$required = @(
    'qenna-writer.exe',
    'Qt6Core.dll',
    'Qt6Widgets.dll',
    'Qt6Multimedia.dll',
    'Qt6TextToSpeech.dll',
    'platforms\qwindows.dll',
    'texttospeech\qtexttospeech_sapi.dll',
    'libstdc++-6.dll',
    'libgcc_s_seh-1.dll',
    'libwinpthread-1.dll',
    'logo',
    'fonts',
    'spell',
    'theme-images',
    'thesaurus'
)
foreach ($item in $required) {
    if (-not (Test-Path (Join-Path $distDir $item))) {
        throw "Item obrigatorio ausente no pacote portatil: $item"
    }
}

$ver = (Get-Content -Path (Join-Path $Root 'VERSION') -Raw).Trim()
$zipPath = Join-Path $Root "qenna-writer-$ver-windows-x64-portable.zip"
if (Test-Path $zipPath) { Remove-Item -Force $zipPath }

Write-Host "==> Compactando $distDir -> $zipPath"
if (Get-Command 7z -ErrorAction SilentlyContinue) {
    & 7z a -tzip -mx=5 $zipPath (Join-Path $distDir '*')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} else {
    Compress-Archive -Path (Join-Path $distDir '*') -DestinationPath $zipPath -Force
}

$zipInfo = Get-Item $zipPath
$sizeMB = [math]::Round($zipInfo.Length / 1MB, 2)
Write-Host ""
Write-Host "OK -> $zipPath ($sizeMB MB)"
Write-Host "Para rodar: descompacte em qualquer pasta e abra qenna-writer.exe"
