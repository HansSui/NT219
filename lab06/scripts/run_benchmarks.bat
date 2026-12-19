@echo off
setlocal
rem Lab 6 benchmark matrix: 1 KiB/16 KiB/1 MiB/8 MiB = 30x1000.
set compiler=%~1
if "%compiler%"=="" set compiler=msvc
set root=%~dp0..
set bin=%root%\build\windows-%compiler%\Release\pqtool.exe
if not exist "%bin%" set bin=%root%\build\windows-%compiler%\pqtool.exe
set out=%root%\output\windows\benchmarks
if defined OUT_DIR set out=%OUT_DIR%
if not exist "%bin%" (
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
)
if not exist "%out%" mkdir "%out%"
del /q "%out%\bench_windows_%compiler%_*.csv" >nul 2>nul
del /q "%out%\summary.csv" "%out%\summary_robust.csv" >nul 2>nul

if not defined RUNS set RUNS=30
if not defined OPS set OPS=1000
if not defined RUNS_KEYGEN set RUNS_KEYGEN=30
if not defined WARMUP set WARMUP=1.0
if not defined SIZES set SIZES=1024,16384,1048576,8388608
if not defined ALGOS set ALGOS=mldsa-44 mldsa-65 mlkem-512 mlkem-768

if not defined PIN_MASK set "PIN_MASK=1"
if not defined PRIORITY set "PRIORITY=high"

set "start_opts=/wait /b /%PRIORITY%"
if not "%PIN_MASK%"=="0" set "start_opts=%start_opts% /affinity %PIN_MASK%"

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
    echo runs: %RUNS%
    echo runs_keygen: %RUNS_KEYGEN%
    echo ops_small_lte_8MiB: %OPS%
    echo ops_above_8MiB: 1
    echo sizes: %SIZES%
    echo algos: %ALGOS%
    echo warmup_s: %WARMUP%
    echo tool: %bin%
) > "%out%\bench_environment.txt"

set "rc=0"
for %%A in (%ALGOS%) do (
    echo Benchmarking %%A...
    start "" %start_opts% "%bin%" bench --algo %%A --sizes %SIZES% --runs %RUNS% --runs-keygen %RUNS_KEYGEN% ^
        --ops %OPS% --warmup %WARMUP% --out "%out%\bench_windows_%compiler%_%%A.csv" --verbose
    if errorlevel 1 set "rc=1" & goto :done
)
python "%root%\scripts\summarize_bench.py" --dir "%out%"
if errorlevel 1 set "rc=1" & goto :done
python "%root%\scripts\plot_bench.py" --dir "%out%" --out-dir "%out%\graphs" --platform "windows-%compiler%"
if errorlevel 1 set "rc=1" & goto :done
echo benchmarks done: %out%

:done
if defined old_scheme powercfg /setactive %old_scheme% >nul 2>&1
exit /b %rc%
