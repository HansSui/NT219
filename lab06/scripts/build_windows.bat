@echo off
setlocal EnableExtensions

rem Build lab06 pqtool.
rem Usage: build_windows.bat [msvc|gcc|clang]
rem   msvc  -> run from "x64 Native Tools Command Prompt for VS"
rem   gcc   -> MinGW g++ on PATH
rem   clang -> MinGW clang++ on PATH

set "root=%~dp0.."
set "compiler=%~1"
if "%compiler%"=="" set "compiler=msvc"

rem OpenSSL >= 3.5 is required for ML-DSA/ML-KEM.
rem OPENSSL_ROOT_DIR is expected to be set globally by the caller; otherwise
rem CMake searches the default/global install paths.
if defined OPENSSL_ROOT_DIR if "%OPENSSL_ROOT_DIR:~-1%"=="\" set "OPENSSL_ROOT_DIR=%OPENSSL_ROOT_DIR:~0,-1%"
set "openssl_sub=%compiler%"
if /i "%compiler%"=="clang" if defined OPENSSL_ROOT_DIR if not exist "%OPENSSL_ROOT_DIR%\libs\openssl\clang\include\openssl\evp.h" set "openssl_sub=gcc"
if defined OPENSSL_ROOT_DIR if exist "%OPENSSL_ROOT_DIR%\libs\openssl\%openssl_sub%\include\openssl\evp.h" set "OPENSSL_ROOT_DIR=%OPENSSL_ROOT_DIR%\libs\openssl\%openssl_sub%"
set "crypto_args="
if defined OPENSSL_ROOT_DIR set "crypto_args=-DOPENSSL_ROOT_DIR="%OPENSSL_ROOT_DIR%""
if defined OPENSSL_ROOT_DIR if exist "%OPENSSL_ROOT_DIR%\bin" set "PATH=%OPENSSL_ROOT_DIR%\bin;%PATH%"

rem Dynamic MSVC runtime (/MD), so the executable does not depend on a
rem static C runtime shipped with the compiler.
if /i "%compiler%"=="msvc" set "crypto_args=%crypto_args% -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL"

set "cache_reset=-U OPENSSL_INCLUDE_DIR -U OPENSSL_CRYPTO_LIBRARY -U OPENSSL_SSL_LIBRARY -U LIB_EAY_RELEASE -U LIB_EAY_DEBUG -U LIB_EAY -U SSL_EAY_RELEASE -U SSL_EAY_DEBUG -U SSL_EAY"
set "cmake=cmake"
set "ctest=ctest"
if /i "%compiler%"=="msvc" goto msvc
if /i "%compiler%"=="gcc" goto mingw
if /i "%compiler%"=="clang" goto mingw
echo usage: %~nx0 [msvc^|gcc^|clang] >&2
exit /b 1

:msvc
set "build=%root%\build\windows-msvc"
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
set "generators=%TEMP%\lab6_cmake_gen.txt"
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
echo [msvc] Using generator: %generator%
if defined OPENSSL_ROOT_DIR echo [msvc] OpenSSL:     %OPENSSL_ROOT_DIR%
"%cmake%" -S "%root%" -B "%build%" -G "%generator%" -A x64 %cache_reset% %crypto_args%
if errorlevel 1 exit /b 1
"%cmake%" --build "%build%" --config Release --parallel
if errorlevel 1 exit /b 1
pushd "%build%"
"%ctest%" -C Release --output-on-failure
set "result=%errorlevel%"
popd
call :save_evidence "%build%" "msvc" "%build%\Release\pqtool.exe"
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
if defined OPENSSL_ROOT_DIR echo [%compiler%] OpenSSL: %OPENSSL_ROOT_DIR%
"%cmake%" -S "%root%" -B "%build%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=%cxx% %cache_reset% %crypto_args%
if errorlevel 1 exit /b 1
"%cmake%" --build "%build%" --parallel
if errorlevel 1 exit /b 1
pushd "%build%"
"%ctest%" --output-on-failure
set "result=%errorlevel%"
popd
call :save_evidence "%build%" "%compiler%" "%build%\pqtool.exe"
exit /b %result%

:save_evidence
rem %1 = build dir, %2 = compiler label, %3 = pqtool path
if not exist "%root%\output\windows\test_results" mkdir "%root%\output\windows\test_results"
if exist "%~1\Testing\Temporary\LastTest.log" copy /y "%~1\Testing\Temporary\LastTest.log" "%root%\output\windows\test_results\ctest_%~2.txt" >nul
if exist "%~3" "%~3" --kat "%root%\kat\pq_vectors.json" > "%root%\output\windows\test_results\kat_%~2.txt" 2>&1
exit /b 0
