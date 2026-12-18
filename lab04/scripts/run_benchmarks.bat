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

(
    echo platform: windows
    echo compiler: %COMPILER%
    echo algos: %ALGOS%
    echo sizes_mib: %SIZES%
    echo io: %IO%
    echo runs: %RUNS_LABEL%
    echo ops: %OPS_LABEL%
    echo warmup_s: %WARMUP%
    echo tool: %TOOL%
) > "%OUTDIR%\bench_environment.txt"

"%TOOL%" bench --algos "%ALGOS%" --sizes "%SIZES%" --io "%IO%" --warmup %WARMUP% %RUNS_ARG% %OPS_ARG% --out "%OUTDIR%\bench_windows_%COMPILER%.csv"
if errorlevel 1 exit /b 1
%PYTHON% "%ROOT%\scripts\summarize_bench.py" --input "%OUTDIR%\bench_windows_%COMPILER%.csv" --out "%OUTDIR%\summary_windows_%COMPILER%.csv"
if errorlevel 1 exit /b 1
%PYTHON% -c "import matplotlib" >nul 2>nul
if errorlevel 1 (
    echo [warn] matplotlib is not installed for %PYTHON%; skipping plots.
    echo        Install it with: %PYTHON% -m pip install matplotlib
) else (
    %PYTHON% "%ROOT%\scripts\plot_bench.py" --input "%OUTDIR%\summary_windows_%COMPILER%.csv" --out-dir "%OUTDIR%\graphs" --platform "Windows %COMPILER%"
    if errorlevel 1 exit /b 1
)
echo benchmarks written to %OUTDIR%
