@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0"
if not exist "lichii.exe" (
  echo Este archivo debe estar junto a lichii.exe.
  pause
  exit /b 1
)
echo 1. Medicion de frametime (sin perfil extra)
echo 2. Diagnostico detallado CPU/GPU (puede reducir FPS)
echo 3. Ejecutar sin instrumentacion
choice /c 123 /n /m "Selecciona: "
set "modo=%errorlevel%"
if not "%modo%"=="1" if not "%modo%"=="2" if not "%modo%"=="3" exit /b 1
set "EDEN_NX2_STUTTER_TRACE="
set "EDEN_NX2_GPU_PROFILE="
if "%modo%"=="3" goto launch
set "EDEN_NX2_STUTTER_TRACE=1"
if "%modo%"=="2" set "EDEN_NX2_GPU_PROFILE=1"
powershell -NoProfile -Command "$ErrorActionPreference='Stop'; @(Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors; Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion; Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory) | Format-List | Out-File -Encoding utf8 'hardware.txt'"
:launch
start "" /wait "%~dp0lichii.exe"
endlocal
