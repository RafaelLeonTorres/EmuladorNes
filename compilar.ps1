# Compila con Visual Studio y deja NesEmu.exe y SDL3.dll en la carpeta principal.
#   .\compilar.ps1             compila
#   .\compilar.ps1 -Pruebas    compila y corre las ROMs de prueba (tests\nes-test-roms)
param([switch]$Pruebas)
$ErrorActionPreference = 'Stop'
$raiz = $PSScriptRoot

$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'No se encontró Visual Studio con las herramientas de C++.' }
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

& $cmake -S $raiz -B "$raiz\build" -A x64
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $cmake --build "$raiz\build" --config Release --parallel
if ($LASTEXITCODE) { exit $LASTEXITCODE }

try { Copy-Item "$raiz\build\Release\NesEmu.exe", "$raiz\build\Release\SDL3.dll" $raiz -Force }
catch { Write-Warning 'No se pudo copiar NesEmu.exe a la carpeta principal: ¿está abierto?'; exit 1 }

if ($Pruebas) {
    $bash = 'C:\Program Files\Git\bin\bash.exe'
    Set-Location $raiz
    & "$raiz\build\Release\cpu_nestest.exe" tests\nes-test-roms\other\nestest.nes tests\nes-test-roms\other\nestest.log
    & $bash tests/suite.sh build/Release/headless.exe tests/nes-test-roms
    & "$raiz\build\Release\app_tests.exe"
    # Menús con un mando virtual: LB+RB abre la pausa y A en "Continuar" vuelve al juego.
    $salida = "$raiz\build\guion.txt"
    Start-Process "$raiz\build\Release\NesEmu.exe" -Wait -RedirectStandardOutput $salida `
        -ArgumentList '--autotest 30 --pad "leftshoulder+rightshoulder a" tests\nes-test-roms\other\nestest.nes'
    if ((Get-Content $salida) -contains 'a -> play') { 'Menús OK' }
    else { Write-Warning 'Falló la prueba de menús'; Get-Content $salida }
}
