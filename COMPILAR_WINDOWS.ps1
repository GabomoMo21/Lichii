param(
    [string]$QtRoot = 'C:\Qt\6.8.3\msvc2022_64',
    [int]$Jobs = 4,
    [switch]$ConfigureOnly,
    [switch]$RunTests
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if ($Jobs -lt 1) { throw 'Jobs debe ser mayor que cero.' }
. .\tools\windows\load-msvc-env.ps1
foreach ($tool in @('cmake','ninja','git','clang-cl','lld-link','llvm-lib')) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "No se encontro $tool. Instale las herramientas descritas en docs/Build.md y docs/Deps.md."
    }
}
$qtCmake = Join-Path $QtRoot 'lib\cmake\Qt6'
if (-not (Test-Path (Join-Path $qtCmake 'Qt6Config.cmake'))) {
    throw "No se encontro Qt en $QtRoot. Use -QtRoot para indicar la instalacion de Qt."
}
$env:PATH = "$(Join-Path $QtRoot 'bin');$env:PATH"
$build = 'build-r2'
$cmakeArgs = @('-S','.', '-B',$build,'-G','Ninja',
    '-DCMAKE_BUILD_TYPE=Release',
    "-DCMAKE_C_COMPILER=$((Get-Command clang-cl).Source)",
    "-DCMAKE_CXX_COMPILER=$((Get-Command clang-cl).Source)",
    "-DCMAKE_LINKER=$((Get-Command lld-link).Source)",
    "-DCMAKE_AR=$((Get-Command llvm-lib).Source)",
    '-DCMAKE_C_FLAGS=-DWIN32 -D_WINDOWS -DNOMINMAX',
    '-DCMAKE_CXX_FLAGS=-DWIN32 -D_WINDOWS -EHsc -DNOMINMAX',
    '-DBUILD_TESTING=ON','-DLICHII_TESTS=ON','-DENABLE_QT=ON',
    '-DENABLE_QT_TRANSLATION=ON','-DLICHII_CMD=ON','-DLICHII_ROOM=OFF',
    '-DLICHII_ROOM_STANDALONE=OFF','-DLICHII_USE_BUNDLED_QT=OFF',
    '-DLICHII_USE_BUNDLED_SDL3=ON','-DUSE_DISCORD_PRESENCE=OFF',
    '-DUSE_CCACHE=OFF',"-DQt6_DIR=$qtCmake")
& cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) { throw 'CMake configure fallo. Revise la salida anterior.' }
if ($ConfigureOnly) { Write-Host 'Configuracion terminada. Dependencias: .cache/cpm'; return }
& cmake --build $build --parallel $Jobs
if ($LASTEXITCODE -ne 0) { throw 'La compilacion fallo.' }
if ($RunTests) {
    & ctest --test-dir $build --output-on-failure --no-tests=error --parallel $Jobs
    if ($LASTEXITCODE -ne 0) { throw 'Las pruebas fallaron; no use la compilacion como estable.' }
}
Write-Host "Compilacion finalizada. Revise $build/bin/lichii.exe y sus DLL. No reemplace su instalacion original."
