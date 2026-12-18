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

for %%A in (%ALGOS%) do (
    echo Benchmarking %%A...
    "%bin%" bench --algo %%A --sizes %SIZES% --runs %RUNS% --runs-keygen %RUNS_KEYGEN% ^
        --ops %OPS% --warmup %WARMUP% --out "%out%\bench_windows_%compiler%_%%A.csv" --verbose
    if errorlevel 1 exit /b 1
)
python "%root%\scripts\summarize_bench.py" --dir "%out%"
python "%root%\scripts\plot_bench.py" --dir "%out%" --out-dir "%out%\graphs" --platform "windows-%compiler%"
echo benchmarks done: %out%
