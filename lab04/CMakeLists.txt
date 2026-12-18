cmake_minimum_required(VERSION 3.16)
project(hashtool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build unit tests" ON)

message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
# OpenSSL 3.x and 4.x both expose the EVP/X509 APIs used here.
if(WIN32)
    set(_ossl_root "${OPENSSL_ROOT_DIR}")
    if(NOT _ossl_root AND DEFINED ENV{OPENSSL_ROOT_DIR})
        set(_ossl_root "$ENV{OPENSSL_ROOT_DIR}")
    endif()
    if(_ossl_root)
        file(TO_CMAKE_PATH "${_ossl_root}" _ossl_root)
        string(REGEX REPLACE "/+$" "" _ossl_root "${_ossl_root}")
        if(MSVC)
            set(_ossl_sub "msvc")
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
            if(EXISTS "${_ossl_root}/libs/openssl/clang/include/openssl/evp.h")
                set(_ossl_sub "clang")
            else()
                set(_ossl_sub "gcc")
            endif()
        else()
            set(_ossl_sub "gcc")
        endif()
        if(EXISTS "${_ossl_root}/libs/openssl/${_ossl_sub}/include/openssl/evp.h")
            set(OPENSSL_ROOT_DIR "${_ossl_root}/libs/openssl/${_ossl_sub}")
        else()
            set(OPENSSL_ROOT_DIR "${_ossl_root}")
        endif()
        if(EXISTS "${OPENSSL_ROOT_DIR}/lib64")
            list(PREPEND CMAKE_LIBRARY_PATH "${OPENSSL_ROOT_DIR}/lib64")
        endif()
    endif()
endif()
find_package(OpenSSL 3.0 REQUIRED)
message(STATUS "OpenSSL: ${OPENSSL_VERSION}")

add_library(hashcore STATIC
    src/hash_core.cpp
    src/sha256_ext.cpp
    src/x509_inspect.cpp
)
target_include_directories(hashcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(hashcore PUBLIC OpenSSL::Crypto)
if(WIN32)
    target_link_libraries(hashcore PUBLIC Ws2_32 Crypt32)
endif()
if(MINGW)
    target_link_libraries(hashcore PUBLIC ws2_32 crypt32 advapi32 user32 bcrypt)
endif()

add_executable(hashtool src/main.cpp)
target_link_libraries(hashtool PRIVATE hashcore)

add_executable(make_certs demos/chosen_prefix_cert/make_certs.cpp)
target_link_libraries(make_certs PRIVATE OpenSSL::Crypto)
if(WIN32)
    target_link_libraries(make_certs PRIVATE Ws2_32 Crypt32)
endif()
if(MINGW)
    target_link_libraries(make_certs PRIVATE ws2_32 crypt32 advapi32 user32 bcrypt)
endif()

if(MSVC)
    target_compile_options(hashcore PRIVATE /W4)
    target_compile_options(hashtool PRIVATE /W4)
    target_compile_options(make_certs PRIVATE /W4)
else()
    target_compile_options(hashcore PRIVATE -Wall -Wextra)
    target_compile_options(hashtool PRIVATE -Wall -Wextra)
    target_compile_options(make_certs PRIVATE -Wall -Wextra)
endif()

if(BUILD_TESTING)
    enable_testing()

    foreach(suite hashes x509 lenext)
        add_executable(test_${suite} tests/test_${suite}.cpp)
        target_include_directories(test_${suite} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests")
        target_link_libraries(test_${suite} PRIVATE hashcore)
        add_test(NAME ${suite} COMMAND test_${suite})
    endforeach()

    add_test(NAME kat COMMAND hashtool --kat "${CMAKE_CURRENT_SOURCE_DIR}/kat/hash_vectors.json")

    if(WIN32)
        add_test(NAME cli COMMAND "${CMAKE_COMMAND}"
                 "-DTOOL=$<TARGET_FILE:hashtool>"
                 "-DKAT=${CMAKE_CURRENT_SOURCE_DIR}/kat/hash_vectors.json"
                 "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli_test"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake")
    else()
        add_test(NAME cli COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh"
                 $<TARGET_FILE:hashtool>)
    endif()

    if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL "3.22")
        set(_test_path_mods)
        if(OPENSSL_CRYPTO_LIBRARY)
            get_filename_component(_ossl_lib_dir "${OPENSSL_CRYPTO_LIBRARY}" DIRECTORY)
            get_filename_component(_ossl_prefix_dir "${_ossl_lib_dir}" DIRECTORY)
            if(EXISTS "${_ossl_prefix_dir}/bin")
                list(APPEND _test_path_mods "PATH=path_list_prepend:${_ossl_prefix_dir}/bin")
            endif()
        endif()
        if(MINGW)
            get_filename_component(_mingw_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
            list(APPEND _test_path_mods "PATH=path_list_prepend:${_mingw_bin_dir}")
        endif()
        if(_test_path_mods)
            set_tests_properties(hashes x509 lenext kat cli PROPERTIES
                ENVIRONMENT_MODIFICATION "${_test_path_mods}")
        endif()
    endif()
endif()

install(TARGETS hashtool make_certs hashcore RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
