@echo off
setlocal EnableExtensions
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "COMPILER=%~1"
if "%COMPILER%"=="" set "COMPILER=msvc"
if /I "%COMPILER%"=="msvc" (
    set "TOOL=%ROOT%\build\windows-msvc\Release\hashtool.exe"
) else (
    set "TOOL=%ROOT%\build\windows-%COMPILER%\hashtool.exe"
)
if not exist "%TOOL%" (
    echo [info] %TOOL% not found; building first.
    call "%ROOT%\scripts\build_windows.bat" %COMPILER%
    if errorlevel 1 exit /b 1
)
if defined OUT_DIR set "OUTDIR=%OUT_DIR%"
if not defined OUTDIR set "OUTDIR=%ROOT%\output\windows\benchmarks"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

rem Prefer the Windows py launcher. The MinGW python on PATH often has no pip
rem or matplotlib, which would break the plot step.
set "PYTHON=python"
where py >nul 2>nul && py -3 -c "import sys" >nul 2>nul && set "PYTHON=py -3"
if not defined ALGOS set ALGOS=sha256,sha512,sha3-256,sha3-512
if not defined SIZES set SIZES=1,100,1024
if not defined IO set IO=stream,mmap
if not defined WARMUP set WARMUP=1

set RUNS_ARG=
if defined RUNS set RUNS_ARG=--runs %RUNS%
set "RUNS_LABEL=%RUNS%"
if not defined RUNS set "RUNS_LABEL=default"
set OPS_ARG=
if defined OPS set OPS_ARG=--ops %OPS%
set "OPS_LABEL=%OPS%"
if not defined OPS set "OPS_LABEL=default"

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
    echo compiler: %COMPILER%
    echo priority: %PRIORITY%
    echo affinity_mask: %PIN_MASK%
    echo algos: %ALGOS%
    echo sizes_mib: %SIZES%
    echo io: %IO%
    echo runs: %RUNS_LABEL%
    echo ops: %OPS_LABEL%
    echo warmup_s: %WARMUP%
    echo tool: %TOOL%
) > "%OUTDIR%\bench_environment.txt"

set "rc=0"
start "" %start_opts% "%TOOL%" bench --algos "%ALGOS%" --sizes "%SIZES%" --io "%IO%" --warmup %WARMUP% %RUNS_ARG% %OPS_ARG% --out "%OUTDIR%\bench_windows_%COMPILER%.csv"
set "rc=%errorlevel%"
if not "%rc%"=="0" goto :done
%PYTHON% "%ROOT%\scripts\summarize_bench.py" --input "%OUTDIR%\bench_windows_%COMPILER%.csv" --out "%OUTDIR%\summary_windows_%COMPILER%.csv"
if errorlevel 1 set "rc=1" & goto :done
%PYTHON% -c "import matplotlib" >nul 2>nul
if errorlevel 1 (
    echo [warn] matplotlib is not installed for %PYTHON%; skipping plots.
    echo        Install it with: %PYTHON% -m pip install matplotlib
) else (
    %PYTHON% "%ROOT%\scripts\plot_bench.py" --input "%OUTDIR%\summary_windows_%COMPILER%.csv" --out-dir "%OUTDIR%\graphs" --platform "Windows %COMPILER%"
    if errorlevel 1 set "rc=1" & goto :done
)
echo benchmarks written to %OUTDIR%

:done
if defined old_scheme powercfg /setactive %old_scheme% >nul 2>&1
exit /b %rc%
