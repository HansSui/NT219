@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Run the full benchmark matrix: every mode x every required size.
rem Usage: run_benchmarks.bat [msvc|gcc|clang]
rem Optional environment: RUNS OPS WARMUP THREADS SIZES MODES PLATFORM OUT KEY PLOT KEEP COOLDOWN
rem A rerun replaces this platform/compiler's CSVs and summaries. Set KEEP=1 to
rem keep older files (for example when running only a subset of modes/sizes).

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

if /i "%compiler%"=="msvc" (
    set "tool=%root%\build\windows-msvc\Release\aestool.exe"
) else (
    set "tool=%root%\build\windows-%compiler%\aestool.exe"
)
if not exist "%tool%" (
    echo missing executable: %tool%
    echo building first: scripts\build_windows.bat %compiler%
    call "%root%\scripts\build_windows.bat" %compiler%
    if errorlevel 1 exit /b 1
)

set "platform=%PLATFORM%"
if "%platform%"=="" set "platform=windows"
set "runs=%RUNS%"
if "%runs%"=="" set "runs=50"
set "ops=%OPS%"
if "%ops%"=="" set "ops=1000"
set "warmup=%WARMUP%"
if "%warmup%"=="" set "warmup=1"
set "threads=%THREADS%"
if "%threads%"=="" set "threads=4"

rem Optional controlled run: PIN_MASK is a hex affinity mask (4 = CPU 2) and
rem PRIORITY is normal|abovenormal|high. Defaults leave scheduling alone.
set "run_opts=/wait /b"
set "priority=%PRIORITY%"
if "%priority%"=="" set "priority=normal"
if not "%priority%"=="normal" set "run_opts=%run_opts% /%priority%"
if defined PIN_MASK if not "%PIN_MASK%"=="0" set "run_opts=%run_opts% /affinity %PIN_MASK%"
set "thread_arg="
if not "%threads%"=="1" set "thread_arg=--threads %threads%"
set "out=%OUT%"
if "%out%"=="" set "out=%root%\output\%platform%\benchmarks"
set "key=%KEY%"
if "%key%"=="" set "key=%root%\output\%platform%\key_bin\key.bin"
set "modes=%MODES%"
if "%modes%"=="" set "modes=ecb cbc ofb cfb ctr xts ccm gcm"
set "sizes=%SIZES%"
if "%sizes%"=="" set "sizes=1024 4096 16384 262144 1048576 8388608"

if not exist "%out%" mkdir "%out%"
if exist "%out%\bench.log" del "%out%\bench.log" >nul 2>nul
if not exist "%out%" (
    echo cannot create output directory: %out% >&2
    exit /b 1
)
if not "%KEEP%"=="1" (
    rem Remove this platform/compiler's previous results so a rerun cannot mix
    rem old and new CSVs. Files from other platforms/compilers are left alone.
    del /q "%out%\bench_%platform%_%compiler%_*.csv" >nul 2>nul
    del /q "%out%\summary.csv" "%out%\summary_classes.csv" "%out%\summary_tag_overhead.csv" "%out%\summary_robust.csv" >nul 2>nul
)
if not exist "%key%" (
    if not exist "%root%\output\%platform%\key_bin" mkdir "%root%\output\%platform%\key_bin"
    set "KEYPATH=%key%"
    powershell -NoProfile -Command "$b=New-Object byte[] 32; [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b); [IO.File]::WriteAllBytes($env:KEYPATH,$b)"
    if errorlevel 1 (
        echo failed to generate key: %key% >&2
        exit /b 1
    )
    echo generated key: %key%
)

echo tool:    %tool%
echo runs:    %runs% per mode/size (%ops% ops/run)
echo warmup:  %warmup%s
echo threads: %threads%
echo modes:   %modes%
echo sizes:   %sizes%
echo out:     %out%

rem Gather system metadata matching run_benchmarks.sh
set "ts=unknown"
for /f "delims=" %%T in ('powershell -NoProfile -Command "Get-Date -Format o" 2^>nul') do set "ts=%%T"
set "cpu_name=unknown"
for /f "delims=" %%C in ('powershell -NoProfile -Command "(Get-CimInstance Win32_Processor | Select-Object -First 1 -ExpandProperty Name).Trim()" 2^>nul') do set "cpu_name=%%C"
set "os_ver=unknown"
for /f "delims=" %%O in ('ver') do set "os_ver=%%O"
set "active_plan=unknown"
for /f "tokens=2 delims=()" %%P in ('powercfg /getactivescheme 2^>nul') do set "active_plan=%%P"
set "pin_label=%PIN_MASK%"
if not defined PIN_MASK set "pin_label=default"

(
    echo timestamp: %ts%
    echo platform: %platform%
    echo os: %os_ver%
    echo cpu: %cpu_name%
    echo logical_cpus: %NUMBER_OF_PROCESSORS%
    echo power_plan: %active_plan%
    echo compiler: %compiler%
    echo priority: %priority%
    echo affinity_mask: %pin_label%
    echo threads: %threads%
    echo runs: %runs%
    echo ops: %ops%
    echo warmup_s: %warmup%
    echo tool: %tool%
) > "%out%\bench_environment.txt"

for %%M in (%modes%) do (
    for %%S in (%sizes%) do (
        set "label=%%S"
        if "%%S"=="1024" set "label=1KB"
        if "%%S"=="4096" set "label=4KB"
        if "%%S"=="16384" set "label=16KB"
        if "%%S"=="262144" set "label=256KB"
        if "%%S"=="1048576" set "label=1MB"
        if "%%S"=="8388608" set "label=8MB"
        if "!label!"=="%%S" set "label=%%SB"

        set "extra="
        if /i "%%M"=="ecb" set "extra=--allow-ecb"

        echo benchmarking %%M !label! - %runs% runs x %ops% ops
        start "" %run_opts% "%tool%" bench --mode %%M --key "%key%" --size %%S --runs %runs% --ops %ops% --warmup %warmup% %thread_arg% --out "%out%\bench_%platform%_%compiler%_%%M_!label!.csv" !extra! >nul 2>>"%out%\bench.log"
        if errorlevel 1 (
            echo failed: %out%\bench_%platform%_%compiler%_%%M_!label!.csv ^(see %out%\bench.log^)
            exit /b 1
        )
        echo   wrote bench_%platform%_%compiler%_%%M_!label!.csv
        rem Optional pause between configurations to reduce sustained thermal
        rem throttling. A value of 0 disables the pause.
        if defined COOLDOWN if not "%COOLDOWN%"=="0" (
            powershell -NoProfile -Command "Start-Sleep -Seconds %COOLDOWN%"
        )
    )
)

if "%PLOT%"=="1" (
    python "%root%\scripts\plot_compare.py" --dir "%out%" --out-dir "%out%\graph"
    if errorlevel 1 echo plot generation failed ^(is matplotlib installed?^)
)

where python >nul 2>nul
if not errorlevel 1 (
    python "%root%\scripts\summarize_bench.py" --dir "%out%"
)

echo done: %out%
endlocal
