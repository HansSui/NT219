@echo off
setlocal EnableExtensions

rem AES-256-GCM vs AES-256-CTR+HMAC throughput and auth-failure timing study on Windows.
rem Mirrors scripts/bench_ctrhmac.sh.
rem Usage: bench_ctrhmac.bat [msvc|gcc|clang]
rem Override with RUNS_SMALL, RUNS_LARGE, OPS_SMALL, OPS_LARGE, WARMUP, PIN_MASK, PRIORITY, OUT_DIR.

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

set "bin=%root%\build\windows-%compiler%\Release\rsatool.exe"
if not exist "%bin%" set "bin=%root%\build\windows-%compiler%\rsatool.exe"
if not exist "%bin%" (
    echo Binary not found at %bin%. Running build_windows.bat first...
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
    if exist "%root%\build\windows-%compiler%\Release\rsatool.exe" (
        set "bin=%root%\build\windows-%compiler%\Release\rsatool.exe"
    )
)

if not defined OUT_DIR set "OUT_DIR=%root%\output\windows\benchmarks"
set "out_dir=%OUT_DIR%"
if not exist "%out_dir%" mkdir "%out_dir%"

if not defined RUNS_SMALL set "RUNS_SMALL=30"
if not defined RUNS_LARGE set "RUNS_LARGE=30"
if not defined OPS_SMALL set "OPS_SMALL=1000"
if not defined OPS_LARGE set "OPS_LARGE=1"
if not defined WARMUP set "WARMUP=1.0"
if not defined PIN_MASK set "PIN_MASK=1"
if not defined PRIORITY set "PRIORITY=high"

set "old_scheme="
for /f "tokens=4" %%G in ('powercfg /getactivescheme 2^>nul') do set "old_scheme=%%G"
powercfg /setactive SCHEME_MIN >nul 2>&1

set "ts=unknown"
for /f "delims=" %%T in ('powershell -NoProfile -Command "Get-Date -Format o" 2^>nul') do set "ts=%%T"
set "cpu_name=unknown"
for /f "delims=" %%C in ('powershell -NoProfile -Command "(Get-CimInstance Win32_Processor | Select-Object -First 1 -ExpandProperty Name).Trim()" 2^>nul') do set "cpu_name=%%C"
set "os_ver=unknown"
for /f "delims=" %%O in ('ver') do set "os_ver=%%O"
set "active_plan=unknown"
for /f "tokens=2 delims=()" %%P in ('powercfg /getactivescheme 2^>nul') do set "active_plan=%%P"

(
    echo timestamp: %ts%
    echo platform: windows
    echo os: %os_ver%
    echo cpu: %cpu_name%
    echo logical_cpus: %NUMBER_OF_PROCESSORS%
    echo power_plan: %active_plan%
    echo compiler: %compiler%
    echo priority: %PRIORITY%
    echo affinity_mask: %PIN_MASK%
    echo threads: 1
    echo runs_small: %RUNS_SMALL%
    echo runs_large: %RUNS_LARGE%
    echo ops_small: %OPS_SMALL%
    echo ops_large: %OPS_LARGE%
    echo warmup_s: %WARMUP%
    echo tool: %bin%
) > "%out_dir%\bench_ctrhmac_environment.txt"

set "start_opts=/wait /b /%PRIORITY%"
if not "%PIN_MASK%"=="0" set "start_opts=%start_opts% /affinity %PIN_MASK%"

set "csv=%out_dir%\bench_ctrhmac_windows_%compiler%.csv"
set "summary=%out_dir%\summary_ctrhmac_%compiler%.csv"
echo CTR+HMAC suite (%compiler%): ^<=1 MiB=%RUNS_SMALL%x%OPS_SMALL%, 100 MiB=%RUNS_LARGE%x%OPS_LARGE%, threads=1, affinity=%PIN_MASK%
start "" %start_opts% "%bin%" bench --cases ctrhmac --runs-small %RUNS_SMALL% --runs-large %RUNS_LARGE% --ops-small %OPS_SMALL% --ops-large %OPS_LARGE% --threads 1 --warmup %WARMUP% --out "%csv%" --verbose
set "rc=%errorlevel%"
if not "%rc%"=="0" goto :done

set "PYTHON=python"
where py >nul 2>nul && py -3 -c "import sys" >nul 2>nul && set "PYTHON=py -3"
%PYTHON% "%root%\scripts\summarize_bench.py" --input "%csv%" --out "%summary%"
if errorlevel 1 set "rc=1" & goto :done
echo wrote %csv%

:done
if defined old_scheme powercfg /setactive %old_scheme% >nul 2>&1
exit /b %rc%
