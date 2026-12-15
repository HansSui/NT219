@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Controlled Lab 1 benchmark run for the MSVC build: High performance plan,
rem high priority, one logical CPU, cooldown between configurations.
rem Usage: bench_windows_controlled.bat [msvc]
rem Refuses to start on battery or when the CPU is busy; set FORCE=1 to skip
rem those preflight checks.

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

if not defined RUNS set "RUNS=50"
if not defined OPS set "OPS=1000"
if not defined THREADS set "THREADS=4"
if not defined PIN_MASK set "PIN_MASK=4"
if not defined PRIORITY set "PRIORITY=high"
if not defined COOLDOWN set "COOLDOWN=5"
if not defined MAX_LOAD set "MAX_LOAD=15"

if not "%FORCE%"=="1" (
    powershell -NoProfile -Command "if (Get-CimInstance Win32_Battery | Where-Object { $_.BatteryStatus -ne 2 }) { exit 1 } else { exit 0 }" >nul 2>nul
    if errorlevel 1 (
        echo [error] host is on battery; connect AC power or set FORCE=1 >&2
        exit /b 1
    )
    set "load="
    for /f "usebackq tokens=*" %%L in (`powershell -NoProfile -Command "(Get-CimInstance Win32_Processor | Measure-Object -Property LoadPercentage -Average).Average" 2^>nul`) do set "load=%%L"
    if defined load if !load! GTR %MAX_LOAD% (
        echo [error] CPU load !load!%% is above %MAX_LOAD%%; close other work or set FORCE=1 >&2
        exit /b 1
    )
)

powercfg /setactive SCHEME_MIN >nul 2>&1
echo [controlled] runs=%RUNS% ops=%OPS% threads=%THREADS% pin=%PIN_MASK% priority=%PRIORITY% cooldown=%COOLDOWN%s
call "%root%\scripts\run_benchmarks.bat" %compiler%
exit /b %errorlevel%
