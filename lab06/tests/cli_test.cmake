# Cross-platform CLI smoke test for Lab 6.
if(NOT DEFINED TOOL OR NOT EXISTS "${TOOL}")
    message(FATAL_ERROR "cli_test.cmake: TOOL is missing or does not exist: '${TOOL}'")
endif()
if(NOT DEFINED WORK_DIR)
    set(WORK_DIR "${CMAKE_CURRENT_BINARY_DIR}/cli_test")
endif()
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

function(run_expect_success name)
    execute_process(COMMAND "${TOOL}" ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}" RESULT_VARIABLE result
        OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${name}: expected success, got ${result}\n${output}${error}")
    endif()
endfunction()

function(run_expect_failure name)
    execute_process(COMMAND "${TOOL}" ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}" RESULT_VARIABLE result
        OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(result EQUAL 0)
        message(FATAL_ERROR "${name}: expected failure, but command succeeded\n${output}${error}")
    endif()
endfunction()

file(WRITE "${WORK_DIR}/msg.bin" "NT219 ML-DSA CLI message")
file(WRITE "${WORK_DIR}/msg2.bin" "different message")

run_expect_success(dsa-keygen keygen --algo mldsa-44 --pub dsa.pub --priv dsa.priv)
run_expect_success(dsa-sign sign --algo mldsa-44 --in msg.bin --priv dsa.priv --out sig.bin)
run_expect_success(dsa-verify verify --algo mldsa-44 --in msg.bin --sig sig.bin --pub dsa.pub)
run_expect_failure(dsa-modified verify --algo mldsa-44 --in msg2.bin --sig sig.bin --pub dsa.pub)

run_expect_success(kem-keygen keygen --algo mlkem-512 --pub kem.pub --priv kem.priv)
run_expect_success(kem-encaps encaps --algo mlkem-512 --pub kem.pub --ct ct.bin --ss ss.bin)
run_expect_success(kem-decaps decaps --algo mlkem-512 --priv kem.priv --ct ct.bin --ss ss2.bin)
file(SHA256 "${WORK_DIR}/ss.bin" ss1_hash)
file(SHA256 "${WORK_DIR}/ss2.bin" ss2_hash)
if(NOT "${ss1_hash}" STREQUAL "${ss2_hash}")
    message(FATAL_ERROR "ML-KEM shared secrets differ")
endif()

run_expect_success(ca-keygen keygen --algo mldsa-44 --pub ca.pub --priv ca.priv)
run_expect_success(subject-keygen keygen --algo mldsa-44 --pub subject.pub --priv subject.priv)
run_expect_success(cert-sign cert sign --algo mldsa-44 --ca-priv ca.priv
    --subject Alice --subject-pub subject.pub --out cert.json)
run_expect_success(cert-verify cert verify --algo mldsa-44 --ca-pub ca.pub --cert cert.json)
run_expect_failure(unknown-algo keygen --algo rsa-2048 --pub p --priv q)

if(DEFINED KAT)
    run_expect_success(kat --kat "${KAT}")
endif()

message(STATUS "cli_test.cmake: all Lab 6 cases passed")
