cmake_minimum_required(VERSION 3.16)
project(aestool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build unit tests" ON)
set(CRYPTOPP_STATIC_CRT "AUTO" CACHE STRING
    "Link the MSVC static runtime (/MT): AUTO (static CRT for cryptlib.lib, dynamic /MD otherwise), ON, or OFF")

set(_cryptopp_root "${CRYPTOPP_ROOT}")
if(NOT _cryptopp_root AND DEFINED ENV{CRYPTOPP_ROOT})
    set(_cryptopp_root "$ENV{CRYPTOPP_ROOT}")
endif()
if(_cryptopp_root)
    file(TO_CMAKE_PATH "${_cryptopp_root}" _cryptopp_root)
    string(REGEX REPLACE "/+$" "" _cryptopp_root "${_cryptopp_root}")
endif()

find_path(CRYPTOPP_INCLUDE_DIR
    NAMES cryptopp/aes.h
    HINTS "${_cryptopp_root}/include" "${_cryptopp_root}")
# Prefer a shared Crypto++ over a static archive (e.g. /usr/local/lib/libcryptopp.a).
if(NOT WIN32)
    set(_cryptopp_suffixes "${CMAKE_FIND_LIBRARY_SUFFIXES}")
    set(CMAKE_FIND_LIBRARY_SUFFIXES ".so")
endif()
if(MSVC)
    find_library(CRYPTOPP_LIBRARY
        NAMES cryptopp crypto++ cryptopp-static cryptlib
        HINTS "${_cryptopp_root}/lib" "${_cryptopp_root}/lib64" "${_cryptopp_root}")
    if(NOT CRYPTOPP_LIBRARY AND EXISTS "${_cryptopp_root}/libs/cryptopp/msvc")
        find_library(CRYPTOPP_LIBRARY
            NAMES cryptlib cryptopp crypto++ cryptopp-static
            HINTS "${_cryptopp_root}/libs/cryptopp/msvc")
    endif()
    # Upstream Crypto++'s Windows DLL (cryptopp.dll) is FIPS-140-2-only and
    # omits XTS, Base64Encoder/Decoder, and channel constants. When both sit in
    # the same folder, select the full static library (cryptlib.lib).
    if(CRYPTOPP_LIBRARY MATCHES "(^|[\\\\/])[Cc][Rr][Yy][Pp][Tt][Oo][Pp][Pp]\\.[Ll][Ii][Bb]$")
        get_filename_component(_cryptopp_lib_dir "${CRYPTOPP_LIBRARY}" DIRECTORY)
        if(EXISTS "${_cryptopp_lib_dir}/cryptopp.dll" AND EXISTS "${_cryptopp_lib_dir}/cryptlib.lib")
            message(STATUS "Skipping FIPS-only cryptopp.dll/cryptopp.lib; using ${_cryptopp_lib_dir}/cryptlib.lib")
            set(CRYPTOPP_LIBRARY "${_cryptopp_lib_dir}/cryptlib.lib" CACHE FILEPATH "Path to Crypto++ library." FORCE)
        endif()
    endif()
elseif(MINGW)
    # MinGW Clang also uses the GCC-built archive; the Clang archive fails at runtime.
    find_library(CRYPTOPP_LIBRARY
        NAMES cryptopp crypto++ cryptopp-static
        HINTS "${_cryptopp_root}/lib" "${_cryptopp_root}/lib64" "${_cryptopp_root}/libs/cryptopp/gcc" "${_cryptopp_root}")
else()
    find_library(CRYPTOPP_LIBRARY
        NAMES cryptopp crypto++ cryptopp-static
        HINTS "${_cryptopp_root}/lib" "${_cryptopp_root}/lib64" "${_cryptopp_root}")
endif()
if(NOT WIN32)
    set(CMAKE_FIND_LIBRARY_SUFFIXES "${_cryptopp_suffixes}")
    if(NOT CRYPTOPP_LIBRARY)
        find_library(CRYPTOPP_LIBRARY
            NAMES cryptopp crypto++ cryptopp-static
            HINTS "${_cryptopp_root}/lib" "${_cryptopp_root}/lib64" "${_cryptopp_root}")
    endif()
endif()

if(NOT CRYPTOPP_INCLUDE_DIR OR NOT CRYPTOPP_LIBRARY)
    message(FATAL_ERROR
        "Crypto++ was not found. Install it (Linux: libcryptopp-dev) or pass "
        "-DCRYPTOPP_ROOT=/path/to/cryptopp.")
endif()

# Default is the dynamic CRT (/MD), which is what vcpkg/DLL builds use.
# When linking a static-CRT cryptlib.lib, AUTO switches to /MT to prevent LNK2038.
if(MSVC AND NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
    set(_use_static_crt OFF)
    string(TOUPPER "${CRYPTOPP_STATIC_CRT}" _crt_mode)
    if(_crt_mode STREQUAL "AUTO")
        if(CRYPTOPP_LIBRARY MATCHES "(^|[\\\\/])[Cc][Rr][Yy][Pp][Tt][Ll][Ii][Bb]\\.[Ll][Ii][Bb]$")
            set(_use_static_crt ON)
            message(STATUS "Detected cryptlib.lib; using MSVC static CRT (/MT). Pass -DCRYPTOPP_STATIC_CRT=OFF for /MD.")
        endif()
    elseif(CRYPTOPP_STATIC_CRT)
        set(_use_static_crt ON)
    endif()
    if(_use_static_crt)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else()
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    endif()
endif()

message(STATUS "Crypto++ headers: ${CRYPTOPP_INCLUDE_DIR}")
message(STATUS "Crypto++ library: ${CRYPTOPP_LIBRARY}")

add_library(aescore src/aescore.cpp src/aesgui.cpp)
target_include_directories(aescore
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src"
    PUBLIC "${CRYPTOPP_INCLUDE_DIR}")
target_link_libraries(aescore PUBLIC "${CRYPTOPP_LIBRARY}")

if(BUILD_SHARED_LIBS)
    target_compile_definitions(aescore PUBLIC AESCORE_SHARED)
    target_compile_definitions(aescore PRIVATE AESCORE_EXPORTS)
endif()

if(CRYPTOPP_LIBRARY MATCHES "cryptopp-static")
    target_compile_definitions(aescore PUBLIC CRYPTOPP_STATIC_LIBRARY)
endif()

find_package(Threads REQUIRED)

add_executable(aestool src/main.cpp)
target_link_libraries(aestool PRIVATE aescore Threads::Threads)

if(MSVC)
    target_compile_options(aescore PRIVATE /W4)
    target_compile_options(aestool PRIVATE /W4)
else()
    target_compile_options(aescore PRIVATE -Wall -Wextra)
    target_compile_options(aestool PRIVATE -Wall -Wextra)
endif()

if(BUILD_TESTING)
    enable_testing()
    add_executable(test_core tests/test_core.cpp)
    target_include_directories(test_core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    target_link_libraries(test_core PRIVATE aescore)
    add_test(NAME aescore COMMAND test_core)
    if(WIN32)
        add_test(NAME cli COMMAND "${CMAKE_COMMAND}"
                 "-DTOOL=$<TARGET_FILE:aestool>"
                 "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli_test"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake")
    else()
        add_test(NAME cli COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh" $<TARGET_FILE:aestool>)
    endif()
    if(MINGW AND CMAKE_VERSION VERSION_GREATER_EQUAL "3.22")
        get_filename_component(_mingw_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        set_tests_properties(aescore cli PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${_mingw_bin_dir}")
    endif()
endif()

install(TARGETS aestool aescore RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
install(FILES src/aesgui.h DESTINATION include)
