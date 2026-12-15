@echo off
setlocal EnableExtensions

rem Bonus C rerun on Windows: table-based AES vs AES-NI, one thread.
rem Writes output\windows\benchmarks\aesni\1t\{soft,ni}\.
rem Usage: run_aesni.bat [msvc|gcc|clang]

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

set "THREADS=1"

set "IMPL=soft"
set "OUT_DIR=%root%\output\windows\benchmarks\aesni\1t\soft"
echo == AES-NI comparison: impl=soft, 1 thread
call "%root%\scripts\run_benchmarks.bat" %compiler%
if errorlevel 1 exit /b 1

set "IMPL=ni"
set "OUT_DIR=%root%\output\windows\benchmarks\aesni\1t\ni"
echo == AES-NI comparison: impl=ni, 1 thread
call "%root%\scripts\run_benchmarks.bat" %compiler%
if errorlevel 1 exit /b 1

echo done: %root%\output\windows\benchmarks\aesni\1t
exit /b 0
