@echo off
setlocal EnableExtensions

rem Build lab02 aestool.
rem Usage: build_windows.bat [msvc|gcc|clang]
rem   msvc  -> run from "Developer Command Prompt for VS"
rem   gcc   -> MinGW g++ on PATH
rem   clang -> MinGW clang++ on PATH

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

rem OpenSSL is oracle-only, but CMake requires it when ENABLE_CROSSVAL=ON.
rem OPENSSL_ROOT_DIR is expected to be set globally by the caller.
set "openssl_sub=%compiler%"
if /i "%compiler%"=="clang" if defined OPENSSL_ROOT_DIR if not exist "%OPENSSL_ROOT_DIR%\libs\openssl\clang" set "openssl_sub=gcc"
if defined OPENSSL_ROOT_DIR if exist "%OPENSSL_ROOT_DIR%\libs\openssl\%openssl_sub%\include\openssl\evp.h" set "OPENSSL_ROOT_DIR=%OPENSSL_ROOT_DIR%\libs\openssl\%openssl_sub%"

set "crypto_args="
if defined OPENSSL_ROOT_DIR set "crypto_args=-DOPENSSL_ROOT_DIR="%OPENSSL_ROOT_DIR%""
if defined OPENSSL_ROOT_DIR if exist "%OPENSSL_ROOT_DIR%\bin" set "PATH=%OPENSSL_ROOT_DIR%\bin;%PATH%"

rem Dynamic MSVC runtime (/MD), so the executable does not depend on a
rem static C runtime shipped with the compiler.
if /i "%compiler%"=="msvc" set "crypto_args=%crypto_args% -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL"

set "cmake=cmake"
if /i "%compiler%"=="msvc" goto msvc
if /i "%compiler%"=="gcc" goto mingw
if /i "%compiler%"=="clang" goto mingw

echo usage: %~nx0 [msvc^|gcc^|clang] >&2
exit /b 1

:msvc
if not defined VSINSTALLDIR (
    for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do set "VSINSTALLDIR=%%i\"
)
if defined VSINSTALLDIR if exist "%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "cmake=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

set "generator=Visual Studio 18 2026"
set "generators=%TEMP%\lab2_cmake_gen.txt"
"%cmake%" --help > "%generators%" 2>nul
findstr /c:"Visual Studio 18 2026" "%generators%" >nul || set "generator=Visual Studio 17 2022"
del "%generators%" >nul 2>nul

echo [msvc] Using generator: %generator%
if defined OPENSSL_ROOT_DIR echo [msvc] OpenSSL:     %OPENSSL_ROOT_DIR%
"%cmake%" -S "%root%" -B "%root%\build\windows-msvc" -G "%generator%" -A x64 %crypto_args%
if errorlevel 1 exit /b 1
"%cmake%" --build "%root%\build\windows-msvc" --config Release --parallel
if errorlevel 1 exit /b 1
pushd "%root%\build\windows-msvc"
ctest -C Release --output-on-failure
set "result=%errorlevel%"
popd
exit /b %result%

:mingw
set "build=%root%\build\windows-%compiler%"
if /i "%compiler%"=="gcc" set "cxx=g++"
if /i "%compiler%"=="clang" set "cxx=clang++"
set "compiler_dir="
for /f "delims=" %%I in ('where %cxx% 2^>nul') do if not defined compiler_dir set "compiler_dir=%%~dpI"
if defined compiler_dir set "PATH=%compiler_dir%;%PATH%"
if defined OPENSSL_ROOT_DIR echo [%compiler%] OpenSSL: %OPENSSL_ROOT_DIR%
"%cmake%" -S "%root%" -B "%build%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=%cxx% %crypto_args%
if errorlevel 1 exit /b 1
"%cmake%" --build "%build%" --parallel
if errorlevel 1 exit /b 1
pushd "%build%"
ctest --output-on-failure
set "result=%errorlevel%"
popd
exit /b %result%
