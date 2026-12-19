@echo off
setlocal EnableExtensions

rem Run the Lab 5 ECDSA/RSA-PSS benchmark matrix on Windows and write CSV,
rem summary and plots. Mirrors scripts/run_benchmarks.sh.
rem Usage: run_benchmarks.bat [msvc|gcc|clang]
rem Override with RUNS, RUNS_KEYGEN, WARMUP, PIN_MASK, PRIORITY or OUT_DIR.

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

set "bin=%root%\build\windows-%compiler%\Release\sigtool.exe"
if not exist "%bin%" set "bin=%root%\build\windows-%compiler%\sigtool.exe"
if not exist "%bin%" (
    echo Binary not found at %bin%. Running build_windows.bat first...
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
)

if not defined OUT_DIR set "OUT_DIR=%root%\output\windows\benchmarks"
set "out_dir=%OUT_DIR%"
if not exist "%out_dir%" mkdir "%out_dir%"

if not defined RUNS set "RUNS=30"
if not defined RUNS_KEYGEN set "RUNS_KEYGEN=30"
if not defined OPS set "OPS=1000"
if not defined WARMUP set "WARMUP=1.0"

rem PIN_MASK: hex CPU affinity mask (no 0x). 1 = logical CPU 0.
rem Set PIN_MASK=0 to disable pinning.
if not defined PIN_MASK set "PIN_MASK=1"
if not defined PRIORITY set "PRIORITY=high"

set "start_opts=/wait /b /%PRIORITY%"
if not "%PIN_MASK%"=="0" set "start_opts=%start_opts% /affinity %PIN_MASK%"

rem Switch to the High performance power plan, restore it afterwards.
set "old_scheme="
for /f "tokens=4" %%G in ('powercfg /getactivescheme 2^>nul') do set "old_scheme=%%G"
powercfg /setactive SCHEME_MIN >nul 2>&1

set "csv=%out_dir%\bench_windows_%compiler%_signatures.csv"
set "summary=%out_dir%\summary_%compiler%.csv"

echo Running Lab 5 signature benchmarks using %compiler%...
echo Matrix: runs %RUNS%, ops %OPS% (<=8 MiB), keygen %RUNS_KEYGEN%, warm-up %WARMUP%s
echo Priority: %PRIORITY%, affinity mask: %PIN_MASK%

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
    echo runs: %RUNS%
    echo runs_keygen: %RUNS_KEYGEN%
    echo ops_small_lte_8MiB: %OPS%
    echo ops_above_8MiB: 1
    echo warmup_s: %WARMUP%
    echo tool: %bin%
) > "%out_dir%\bench_environment.txt"

start "" %start_opts% "%bin%" bench --runs %RUNS% --runs-keygen %RUNS_KEYGEN% --ops %OPS% --warmup %WARMUP% --out "%csv%" --verbose
set "rc=%errorlevel%"
if not "%rc%"=="0" (
    echo FAIL: benchmark run
    goto done
)

python "%root%\scripts\summarize_bench.py" --input "%csv%" --out "%summary%"
if errorlevel 1 set "rc=1" & goto done
python "%root%\scripts\plot_bench.py" --input "%csv%" --out-dir "%out_dir%\graph" --platform "windows-%compiler%"
if errorlevel 1 set "rc=1" & goto done

echo Windows benchmarks completed. Results stored in %out_dir%

:done
if defined old_scheme powercfg /setactive %old_scheme% >nul 2>&1
exit /b %rc%
