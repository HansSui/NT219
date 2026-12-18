@echo off
setlocal EnableExtensions

rem Build lab01 aestool.
rem Usage: build_windows.bat [msvc|gcc|clang]
rem   msvc  -> run from a "Developer Command Prompt for VS 2026" (or 2022)
rem   gcc   -> MinGW g++ on PATH
rem   clang -> MinGW clang++ on PATH
rem
rem Optional environment:
rem   CRYPTOPP_ROOT  Crypto++ prefix (set globally by the caller)

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

rem --- Crypto++ location -------------------------------------------------
rem Optional CRYPTOPP_ROOT only helps CMake find a non-default install
rem (<root>\include, <root>\lib, or <root>\libs\cryptopp\<compiler>).
rem CMakeLists.txt auto-selects /MT for cryptlib.lib and /MD otherwise.

if defined CRYPTOPP_ROOT if "%CRYPTOPP_ROOT:~-1%"=="\" set "CRYPTOPP_ROOT=%CRYPTOPP_ROOT:~0,-1%"
set "crypto_args="
if defined CRYPTOPP_ROOT set "crypto_args=-DCRYPTOPP_ROOT="%CRYPTOPP_ROOT%""

set "cmake=cmake"
set "ctest=ctest"

if /i "%compiler%"=="msvc" goto msvc
if /i "%compiler%"=="gcc" goto mingw
if /i "%compiler%"=="clang" goto mingw
echo usage: %~nx0 [msvc^|gcc^|clang] >&2
exit /b 1

:msvc
set "vs_ver="
if defined VisualStudioVersion set "vs_ver=%VisualStudioVersion%"
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined VSINSTALLDIR if exist "%vswhere%" (
    for /f "usebackq tokens=*" %%i in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do set "VSINSTALLDIR=%%i\"
)
if not defined vs_ver if exist "%vswhere%" (
    for /f "usebackq tokens=*" %%i in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion 2^>nul`) do set "vs_ver=%%i"
)
if defined VSINSTALLDIR if not "%VSINSTALLDIR:~-1%"=="\" set "VSINSTALLDIR=%VSINSTALLDIR%\"
if defined VSINSTALLDIR if exist "%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
    set "cmake=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    if exist "%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe" set "ctest=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"
)

set "generator=%CMAKE_GENERATOR%"
if not defined generator if defined vs_ver (
    for /f "tokens=1 delims=." %%v in ("%vs_ver%") do (
        if "%%v"=="18" set "generator=Visual Studio 18 2026"
        if "%%v"=="17" set "generator=Visual Studio 17 2022"
        if "%%v"=="16" set "generator=Visual Studio 16 2019"
    )
)
set "generators=%TEMP%\aestool_cmake_generators.txt"
if not defined generator (
    "%cmake%" --help > "%generators%" 2>nul
    findstr /c:"Visual Studio 18 2026" "%generators%" >nul && set "generator=Visual Studio 18 2026"
)
if not defined generator (
    findstr /c:"Visual Studio 17 2022" "%generators%" >nul && set "generator=Visual Studio 17 2022"
)
if exist "%generators%" del "%generators%" >nul 2>nul
if not defined generator (
    echo No Visual Studio generator found. Open a Developer Command Prompt for VS and retry. >&2
    exit /b 1
)

echo [msvc] cmake:     %cmake%
echo [msvc] generator: %generator%
if defined CRYPTOPP_ROOT echo [msvc] cryptopp:  %CRYPTOPP_ROOT%

"%cmake%" -S "%root%" -B "%root%\build\windows-msvc" -G "%generator%" -A x64 ^
    -U CRYPTOPP_LIBRARY -U CRYPTOPP_INCLUDE_DIR -U CRYPTOPP_STATIC_CRT -U CMAKE_MSVC_RUNTIME_LIBRARY ^
    %crypto_args%
if errorlevel 1 exit /b 1
"%cmake%" --build "%root%\build\windows-msvc" --config Release --parallel
if errorlevel 1 exit /b 1
pushd "%root%\build\windows-msvc"
"%ctest%" -C Release --output-on-failure
set "result=%errorlevel%"
popd
exit /b %result%

:mingw
set "build=%root%\build\windows-%compiler%"
if /i "%compiler%"=="gcc" set "cxx=g++"
if /i "%compiler%"=="clang" set "cxx=clang++"
set "compiler_dir="
for /f "delims=" %%I in ('where %cxx% 2^>nul') do if not defined compiler_dir set "compiler_dir=%%~dpI"
if not defined compiler_dir (
    echo %cxx% was not found on PATH. >&2
    exit /b 1
)
set "PATH=%compiler_dir%;%PATH%"
"%cmake%" -S "%root%" -B "%build%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=%cxx% ^
    -U CRYPTOPP_LIBRARY -U CRYPTOPP_INCLUDE_DIR ^
    %crypto_args%
if errorlevel 1 exit /b 1
"%cmake%" --build "%build%" --parallel
if errorlevel 1 exit /b 1
pushd "%build%"
"%ctest%" --output-on-failure
set "result=%errorlevel%"
popd
exit /b %result%
