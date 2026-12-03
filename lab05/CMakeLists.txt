cmake_minimum_required(VERSION 3.16)
project(sigtool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build unit tests" ON)

message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
# OpenSSL >= 3.2 is required for the provider's deterministic ECDSA nonce-type.
find_package(OpenSSL 3.2 REQUIRED)
message(STATUS "OpenSSL: ${OPENSSL_VERSION}")

add_library(sigcore STATIC
    src/keyio.cpp
    src/ecdsa.cpp
    src/rsapss.cpp
    src/formula.cpp
)
target_include_directories(sigcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(sigcore PUBLIC OpenSSL::Crypto)

add_executable(sigtool src/main.cpp)
target_link_libraries(sigtool PRIVATE sigcore)

if(MSVC)
    target_compile_options(sigcore PRIVATE /W4)
    target_compile_options(sigtool PRIVATE /W4)
else()
    target_compile_options(sigcore PRIVATE -Wall -Wextra)
    target_compile_options(sigtool PRIVATE -Wall -Wextra)
endif()

if(BUILD_TESTING)
    enable_testing()

    foreach(suite ecdsa rsapss formula negative)
        add_executable(test_${suite} tests/test_${suite}.cpp)
        target_include_directories(test_${suite} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests")
        target_link_libraries(test_${suite} PRIVATE sigcore)
        add_test(NAME ${suite} COMMAND test_${suite})
    endforeach()

    add_test(NAME kat COMMAND sigtool --kat "${CMAKE_CURRENT_SOURCE_DIR}/kat/signature_vectors.json")

    if(WIN32)
        add_test(NAME cli COMMAND "${CMAKE_COMMAND}"
                 "-DTOOL=$<TARGET_FILE:sigtool>"
                 "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli_test"
                 "-DKAT=${CMAKE_CURRENT_SOURCE_DIR}/kat/signature_vectors.json"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake")
    else()
        add_test(NAME cli COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh"
                 $<TARGET_FILE:sigtool>)
    endif()
endif()

install(TARGETS sigtool sigcore RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
