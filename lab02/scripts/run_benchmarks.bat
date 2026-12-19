@echo off
setlocal EnableExtensions

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

set "bin=%root%\build\windows-%compiler%\Release\aestool.exe"
if not exist "%bin%" set "bin=%root%\build\windows-%compiler%\aestool.exe"
if not exist "%bin%" (
    echo Executable not found at %bin%. Building first...
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
)

set "out_dir=%root%\output\windows\benchmarks"
if defined OUT_DIR set "out_dir=%OUT_DIR%"

rem Chosen matrix: 1 MiB/30x1000 ops, 100 MiB/100x1, 1 GiB/30x1.
rem Override with RUNS, RUNS_1MB, RUNS_100MB, RUNS_1GB, or BENCH_1GB=0.
if not defined RUNS_1MB set "RUNS_1MB=30"
if not defined RUNS_100MB set "RUNS_100MB=100"
if not defined RUNS_1GB set "RUNS_1GB=30"
set "OPS_1MB=1000"
set "OPS_100MB=1"
set "OPS_1GB=1"
if defined RUNS (
    set "RUNS_1MB=%RUNS%"
    set "RUNS_100MB=%RUNS%"
    set "RUNS_1GB=%RUNS%"
)
if not defined BENCH_1GB set "BENCH_1GB=1"
if not defined WARMUP set "WARMUP=1.0"
if not defined THREADS set "THREADS=4"
rem soft keeps the pure-software baseline; use IMPL=ni or IMPL=auto explicitly.
if not defined IMPL set "IMPL=soft"

rem ---- Noise reduction ----
rem PIN_MASK: hex CPU affinity mask (no 0x). F = logical CPUs 0-3, 4 = CPU 2.
rem PRIORITY: high | abovenormal | normal
if not defined PIN_MASK (
    if %THREADS% GTR 1 (set "PIN_MASK=F") else (set "PIN_MASK=4")
)
if not defined PRIORITY set "PRIORITY=high"

if %THREADS% GTR 1 if "%PIN_MASK%"=="4" (
    echo WARNING: PIN_MASK=4 pins all %THREADS% threads to one CPU; use PIN_MASK=F.
)

set "start_opts=/wait /b /%PRIORITY%"
if not "%PIN_MASK%"=="0" set "start_opts=%start_opts% /affinity %PIN_MASK%"

rem Switch to High performance power plan, restore it afterwards.
set "old_scheme="
for /f "tokens=4" %%G in ('powercfg /getactivescheme 2^>nul') do set "old_scheme=%%G"
powercfg /setactive SCHEME_MIN >nul 2>&1

echo Running Lab 2 AES-128 CTR benchmarks using %compiler%...
set "matrix=Matrix: 1 MiB/%RUNS_1MB%x%OPS_1MB% ops, 100 MiB/%RUNS_100MB%x%OPS_100MB% op"
if "%BENCH_1GB%"=="1" set "matrix=%matrix%, 1 GiB/%RUNS_1GB%x%OPS_1GB% op"
echo %matrix%, warm-up %WARMUP%s
echo Priority: %PRIORITY%, affinity mask: %PIN_MASK%, threads: %THREADS%, impl: %IMPL%
echo Results: %out_dir%

if not exist "%out_dir%" mkdir "%out_dir%"
if not "%KEEP%"=="1" (
    del /q "%out_dir%\bench_windows_%compiler%_ctr_*.csv" >nul 2>nul
    del /q "%out_dir%\summary.csv" "%out_dir%\summary_robust.csv" >nul 2>nul
)

rem Gather system metadata matching run_benchmarks.sh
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
    echo threads: %THREADS%
    echo impl: %IMPL%
    echo runs_1mb: %RUNS_1MB%
    echo runs_100mb: %RUNS_100MB%
    echo runs_1gb: %RUNS_1GB%
    echo ops_1mb: %OPS_1MB%
    echo ops_100mb: %OPS_100MB%
    echo ops_1gb: %OPS_1GB%
    echo warmup_s: %WARMUP%
    echo tool: %bin%
) > "%out_dir%\bench_environment.txt"

set "rc=0"
call :run_one 1048576 %RUNS_1MB% %OPS_1MB%
if errorlevel 1 set "rc=1" & goto :done
call :run_one 104857600 %RUNS_100MB% %OPS_100MB%
if errorlevel 1 set "rc=1" & goto :done
if "%BENCH_1GB%"=="1" (
    call :run_one 1073741824 %RUNS_1GB% %OPS_1GB%
    if errorlevel 1 set "rc=1" & goto :done
)

echo Windows benchmarks completed. Results stored in %out_dir%

if exist "%root%\scripts\summarize_bench.py" (
    where python >nul 2>&1
    if not errorlevel 1 (
        python "%root%\scripts\summarize_bench.py" --dir "%out_dir%"
    ) else (
        where py >nul 2>&1
        if not errorlevel 1 py -3 "%root%\scripts\summarize_bench.py" --dir "%out_dir%"
    )
)

:done
if defined old_scheme powercfg /setactive %old_scheme% >nul 2>&1
exit /b %rc%

:run_one
set "size=%~1"
set "runs=%~2"
set "ops=%~3"
set "csv=%out_dir%\bench_windows_%compiler%_ctr_%size%.csv"
echo Benchmarking size %size% bytes, %runs% runs x %ops% ops -^> %csv%
start "" %start_opts% "%bin%" bench --mode ctr --size %size% --runs %runs% --ops %ops% --warmup %WARMUP% --threads %THREADS% --impl %IMPL% --verbose --out "%csv%"
if errorlevel 1 (
    echo FAIL: benchmark size=%size%
    exit /b 1
)
exit /b 0