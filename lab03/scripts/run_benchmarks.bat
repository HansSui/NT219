@echo off
setlocal EnableExtensions

rem Run the Lab 3 RSA/hybrid benchmark matrix on Windows and write CSV, summary
rem and plots. Mirrors scripts/run_benchmarks.sh.
rem Usage: run_benchmarks.bat [msvc|gcc|clang]
rem Override with RUNS, OPS, RUNS_RSA, RUNS_SMALL, RUNS_LARGE, OPS_RSA, OPS_SMALL,
rem OPS_LARGE, WARMUP, THREADS, PIN_MASK, PRIORITY or OUT_DIR.

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

set "bin=%root%\build\windows-%compiler%\Release\rsatool.exe"
if not exist "%bin%" set "bin=%root%\build\windows-%compiler%\rsatool.exe"

echo [%TIME:~0,8%] [1/4] Checking binary: %bin%
if not exist "%bin%" (
    echo [%TIME:~0,8%] [1/4] Building binary with build_windows.bat...
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
    if exist "%root%\build\windows-%compiler%\Release\rsatool.exe" (
        set "bin=%root%\build\windows-%compiler%\Release\rsatool.exe"
    )
)

if not defined OUT_DIR set "OUT_DIR=%root%\output\windows\benchmarks"
set "out_dir=%OUT_DIR%"
if not exist "%out_dir%" mkdir "%out_dir%"

rem Chosen matrix: RSA 30x1000, AES/hybrid <=1 MiB 30x1000, 100 MiB 100x1.
if not defined RUNS_RSA set "RUNS_RSA=30"
if not defined RUNS_SMALL set "RUNS_SMALL=30"
if not defined RUNS_LARGE set "RUNS_LARGE=100"
if defined RUNS (
    set "RUNS_RSA=%RUNS%"
    set "RUNS_SMALL=%RUNS%"
    set "RUNS_LARGE=%RUNS%"
)

if not defined OPS_RSA set "OPS_RSA=1000"
if not defined OPS_SMALL set "OPS_SMALL=1000"
if not defined OPS_LARGE set "OPS_LARGE=1"
if defined OPS (
    set "OPS_RSA=%OPS%"
    set "OPS_SMALL=%OPS%"
    set "OPS_LARGE=%OPS%"
)

if not defined WARMUP set "WARMUP=1.0"
if not defined THREADS set "THREADS=4"

rem PIN_MASK: hex CPU affinity mask (no 0x). F = logical CPUs 0-3, 4 = CPU 2.
rem Set PIN_MASK=0 to disable pinning.
if not defined PIN_MASK (
    if %THREADS% GTR 1 (set "PIN_MASK=F") else (set "PIN_MASK=4")
)
if not defined PRIORITY set "PRIORITY=high"

if %THREADS% GTR 1 if "%PIN_MASK%"=="4" (
    echo WARNING: PIN_MASK=4 selects one logical CPU; %THREADS% threads will share it. Use PIN_MASK=0 or a 4-CPU mask such as PIN_MASK=F.
)

rem Switch to the High performance power plan, restore it afterwards.
set "old_scheme="
for /f "tokens=4" %%G in ('powercfg /getactivescheme 2^>nul') do set "old_scheme=%%G"
powercfg /setactive SCHEME_MIN >nul 2>&1

rem Gather hardware/OS metadata matching run_benchmarks.sh
set "ts=unknown"
for /f "delims=" %%T in ('powershell -NoProfile -Command "Get-Date -Format o" 2^>nul') do set "ts=%%T"
set "cpu_name=unknown"
for /f "delims=" %%C in ('powershell -NoProfile -Command "(Get-CimInstance Win32_Processor | Select-Object -First 1 -ExpandProperty Name).Trim()" 2^>nul') do set "cpu_name=%%C"
set "os_ver=unknown"
for /f "delims=" %%O in ('ver') do set "os_ver=%%O"
set "active_plan=unknown"
for /f "tokens=2 delims=()" %%P in ('powercfg /getactivescheme 2^>nul') do set "active_plan=%%P"

>  "%out_dir%\bench_environment.txt" echo timestamp: %ts%
>> "%out_dir%\bench_environment.txt" echo platform: windows
>> "%out_dir%\bench_environment.txt" echo os: %os_ver%
>> "%out_dir%\bench_environment.txt" echo cpu: %cpu_name%
>> "%out_dir%\bench_environment.txt" echo logical_cpus: %NUMBER_OF_PROCESSORS%
>> "%out_dir%\bench_environment.txt" echo power_plan: %active_plan%
>> "%out_dir%\bench_environment.txt" echo compiler: %compiler%
>> "%out_dir%\bench_environment.txt" echo priority: %PRIORITY%
>> "%out_dir%\bench_environment.txt" echo affinity_mask: %PIN_MASK%
>> "%out_dir%\bench_environment.txt" echo threads: %THREADS%
>> "%out_dir%\bench_environment.txt" echo runs_rsa: %RUNS_RSA%
>> "%out_dir%\bench_environment.txt" echo runs_small: %RUNS_SMALL%
>> "%out_dir%\bench_environment.txt" echo runs_large: %RUNS_LARGE%
>> "%out_dir%\bench_environment.txt" echo ops_rsa: %OPS_RSA%
>> "%out_dir%\bench_environment.txt" echo ops_small: %OPS_SMALL%
>> "%out_dir%\bench_environment.txt" echo ops_large: %OPS_LARGE%
>> "%out_dir%\bench_environment.txt" echo warmup_s: %WARMUP%
>> "%out_dir%\bench_environment.txt" echo tool: %bin%

set "csv=%out_dir%\bench_windows_%compiler%_rsa_hybrid.csv"
set "summary=%out_dir%\summary_%compiler%.csv"

echo [%TIME:~0,8%] [2/4] Lab 3 benchmark (%compiler%): RSA=%RUNS_RSA%x%OPS_RSA%, ^<=1MiB=%RUNS_SMALL%x%OPS_SMALL%, 100MiB=%RUNS_LARGE%x%OPS_LARGE%
echo threads=%THREADS%, affinity=%PIN_MASK%, priority=%PRIORITY%, warmup=%WARMUP%s -^> %csv%

set "bench_args=bench --runs-rsa %RUNS_RSA% --runs-small %RUNS_SMALL% --runs-large %RUNS_LARGE% --ops-rsa %OPS_RSA% --ops-small %OPS_SMALL% --ops-large %OPS_LARGE% --threads %THREADS% --warmup %WARMUP% --out \"%csv%\" --verbose"

powershell -NoProfile -Command ^
  "$p = Start-Process -FilePath '%bin%' -ArgumentList '%bench_args%' -NoNewWindow -PassThru;" ^
  "try { $p.PriorityClass = '%PRIORITY%'; if ('%PIN_MASK%' -ne '0') { $p.ProcessorAffinity = [IntPtr]([Convert]::ToInt64('%PIN_MASK%', 16)) } } catch {};" ^
  "$sw = [Diagnostics.Stopwatch]::StartNew();" ^
  "$lastWall = 0.0; $lastCpu = 0.0;" ^
  "while (-not $p.WaitForExit(15000)) {" ^
  "  $p.Refresh();" ^
  "  $wall = $sw.Elapsed.TotalSeconds;" ^
  "  $cpu = $p.TotalProcessorTime.TotalSeconds;" ^
  "  $pct = if ($wall -gt $lastWall) { [math]::Round((($cpu - $lastCpu) / ($wall - $lastWall)) * 100, 1) } else { '?' };" ^
  "  $lastWall = $wall; $lastCpu = $cpu;" ^
  "  Write-Host ('[{0}] [2/4] Still running rsatool... ({1}s elapsed | CPU: {2}%%)' -f (Get-Date -Format 'HH:mm:ss'), [int]$wall, $pct)" ^
  "}" ^
  "exit $p.ExitCode"

set "rc=%errorlevel%"
if not "%rc%"=="0" (
    echo FAIL: benchmark run
    goto done
)

set "py_cmd=python"
where python >nul 2>&1
if errorlevel 1 (
    where py >nul 2>&1
    if not errorlevel 1 set "py_cmd=py -3"
)

echo [%TIME:~0,8%] [3/4] Summarizing CSV -^> summary_%compiler%.csv
%py_cmd% "%root%\scripts\summarize_bench.py" --input "%csv%" --out "%summary%"
if errorlevel 1 set "rc=1" & goto done

echo [%TIME:~0,8%] [4/4] Plotting graphs -^> %out_dir%\graph
%py_cmd% "%root%\scripts\plot_bench.py" --input "%csv%" --out-dir "%out_dir%\graph" --platform "windows-%compiler%"
if errorlevel 1 set "rc=1" & goto done

echo [%TIME:~0,8%] benchmarks done: %out_dir%

:done
if defined old_scheme powercfg /setactive %old_scheme% >nul 2>&1
exit /b %rc%