@echo off
setlocal EnableExtensions

rem Reruns the OpenSSL CTR oracle used for the Lab 2 comparison table.
rem Policy: 30 x 1000 at 1 MiB, 100 x 1 at 100 MiB, 30 x 1 at 1 GiB.
rem Usage: run_openssl.bat [msvc|gcc|clang]

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

if /i "%compiler%"=="msvc" (
    set "bin=%root%\build\windows-msvc\Release\bench_openssl.exe"
) else (
    set "bin=%root%\build\windows-%compiler%\bench_openssl.exe"
)
if not exist "%bin%" (
    echo missing %bin%; building first
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
)

if not defined OUT_DIR set "OUT_DIR=%root%\output\windows\benchmarks\openssl"
if not defined THREADS set "THREADS=4"
set "out=%OUT_DIR%"
if not exist "%out%" mkdir "%out%"

del /q "%out%\bench_openssl_%compiler%_ctr_*.csv" >nul 2>nul
del /q "%out%\summary.csv" "%out%\summary_robust.csv" >nul 2>nul

(
    echo platform: windows
    echo compiler: %compiler%
    echo threads: %THREADS%
    echo runs_1mb: 30
    echo runs_100mb: 100
    echo runs_1gb: 30
    echo ops_1mb: 1000
    echo ops_100mb: 1
    echo ops_1gb: 1
    echo tool: %bin%
) > "%out%\bench_environment.txt"

"%bin%" --size 1048576 --runs 30 --ops 1000 --warmup 1.0 --threads %THREADS% --out "%out%\bench_openssl_%compiler%_ctr_1048576.csv"
if errorlevel 1 exit /b 1
"%bin%" --size 104857600 --runs 100 --ops 1 --warmup 1.0 --threads %THREADS% --out "%out%\bench_openssl_%compiler%_ctr_104857600.csv"
if errorlevel 1 exit /b 1
"%bin%" --size 1073741824 --runs 30 --ops 1 --warmup 1.0 --threads %THREADS% --out "%out%\bench_openssl_%compiler%_ctr_1073741824.csv"
if errorlevel 1 exit /b 1

python "%root%\scripts\summarize_bench.py" --dir "%out%"
echo done: %out%
