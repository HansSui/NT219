cmake_minimum_required(VERSION 3.16)
project(pqtool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build unit tests" ON)

message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
# ML-DSA and ML-KEM entered OpenSSL 3.5; the course install is 4.0.x.
find_package(OpenSSL 3.5 REQUIRED)
message(STATUS "OpenSSL: ${OPENSSL_VERSION}")

add_library(pqcore STATIC
    src/pq.cpp
    src/pqcert.cpp
)
target_include_directories(pqcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(pqcore PUBLIC OpenSSL::Crypto)

add_executable(pqtool src/main.cpp)
target_link_libraries(pqtool PRIVATE pqcore)

if(MSVC)
    target_compile_options(pqcore PRIVATE /W4)
    target_compile_options(pqtool PRIVATE /W4)
else()
    target_compile_options(pqcore PRIVATE -Wall -Wextra)
    target_compile_options(pqtool PRIVATE -Wall -Wextra)
endif()

if(BUILD_TESTING)
    enable_testing()

    foreach(suite mldsa mlkem pqcert negative)
        add_executable(test_${suite} tests/test_${suite}.cpp)
        target_include_directories(test_${suite} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests")
        target_link_libraries(test_${suite} PRIVATE pqcore)
        add_test(NAME ${suite} COMMAND test_${suite})
    endforeach()

    add_test(NAME kat COMMAND pqtool --kat "${CMAKE_CURRENT_SOURCE_DIR}/kat/pq_vectors.json")

    if(WIN32)
        add_test(NAME cli COMMAND "${CMAKE_COMMAND}"
                 "-DTOOL=$<TARGET_FILE:pqtool>"
                 "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli_test"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake")
    else()
        add_test(NAME cli COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh"
                 $<TARGET_FILE:pqtool>)
    endif()
endif()

install(TARGETS pqtool pqcore RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
