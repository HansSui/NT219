# Cross-platform CLI smoke test for Lab 5.
if(NOT DEFINED TOOL OR NOT EXISTS "${TOOL}")
    message(FATAL_ERROR "cli_test.cmake: TOOL is missing or does not exist: '${TOOL}'")
endif()
if(NOT DEFINED WORK_DIR)
    set(WORK_DIR "${CMAKE_CURRENT_BINARY_DIR}/cli_test")
endif()
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

function(run_expect_success name)
    execute_process(
        COMMAND "${TOOL}" ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${name}: expected success, got ${result}\n${output}${error}")
    endif()
endfunction()

function(run_expect_failure name)
    execute_process(
        COMMAND "${TOOL}" ${ARGN}
        WORKING_DIRECTORY "${WORK_DIR}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error)
    if(result EQUAL 0)
        message(FATAL_ERROR "${name}: expected failure, but command succeeded\n${output}${error}")
    endif()
endfunction()

file(WRITE "${WORK_DIR}/msg.bin" "detached signature payload")
file(WRITE "${WORK_DIR}/msg2.bin" "different payload")

run_expect_success(ec-keygen keygen --algo ecdsa-p256 --pub ec.pub --priv ec.priv)
run_expect_success(ec384-keygen keygen --algo ecdsa-p384 --pub ec384.pub --priv ec384.priv)
run_expect_success(rsa-keygen keygen --algo rsa-pss-3072 --pub rsa.pub --priv rsa.priv)
foreach(file ec.pub ec.priv ec384.pub ec384.priv rsa.pub rsa.priv)
    if(NOT EXISTS "${WORK_DIR}/${file}")
        message(FATAL_ERROR "keygen did not write ${file}")
    endif()
endforeach()

run_expect_success(ec-sign sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.sig)
run_expect_success(ec-verify verify --algo ecdsa-p256 --in msg.bin --sig ec.sig --pub ec.pub)
run_expect_success(ec-sign-raw sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.raw --encode raw)
run_expect_success(ec-verify-raw verify --algo ecdsa-p256 --in msg.bin --sig ec.raw --pub ec.pub --decode raw)
run_expect_success(ec-sign-b64 sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.b64 --encode base64)
run_expect_success(ec-verify-b64 verify --algo ecdsa-p256 --in msg.bin --sig ec.b64 --pub ec.pub --decode base64)

run_expect_success(ec384-sign sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.sig)
run_expect_success(ec384-verify verify --algo ecdsa-p384 --in msg.bin --sig ec384.sig --pub ec384.pub)
run_expect_success(ec384-sign-raw sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.raw --encode raw)
run_expect_success(ec384-verify-raw verify --algo ecdsa-p384 --in msg.bin --sig ec384.raw --pub ec384.pub --decode raw)
run_expect_success(ec384-sign-b64 sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.b64 --encode base64)
run_expect_success(ec384-verify-b64 verify --algo ecdsa-p384 --in msg.bin --sig ec384.b64 --pub ec384.pub --decode base64)
run_expect_success(ec384-sign-hash sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.hash.sig --hash sha384)
run_expect_success(ec384-verify-hash verify --algo ecdsa-p384 --in msg.bin --sig ec384.hash.sig --pub ec384.pub --hash SHA-384)

run_expect_success(rsa-der-keygen keygen --algo rsa-pss-3072 --format der --pub rsa.pub.der --priv rsa.priv.der)
run_expect_success(rsa-der-sign sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv.der --out rsa.der.sig)
run_expect_success(rsa-der-verify verify --algo rsa-pss-3072 --in msg.bin --sig rsa.der.sig --pub rsa.pub.der)

run_expect_success(rsa-sign sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv --out rsa.sig)
run_expect_success(rsa-verify verify --algo rsa-pss-3072 --in msg.bin --sig rsa.sig --pub rsa.pub)
run_expect_success(rsa-sign-b64 sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv --out rsa.b64 --encode base64)
run_expect_success(rsa-verify-b64 verify --algo rsa-pss-3072 --in msg.bin --sig rsa.b64 --pub rsa.pub --decode base64)

run_expect_success(ec-formula-verify verify --algo ecdsa-p256 --in msg.bin --sig ec.sig --pub ec.pub --impl formula)
run_expect_success(ec-formula-sign sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.formula.sig --impl formula)
run_expect_success(ec-formula-sign-verify verify --algo ecdsa-p256 --in msg.bin --sig ec.formula.sig --pub ec.pub)
run_expect_success(rsa-formula-verify verify --algo rsa-pss-3072 --in msg.bin --sig rsa.sig --pub rsa.pub --impl formula)
run_expect_failure(ec384-formula-sign sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out p384.formula.sig --impl formula)
run_expect_failure(ec384-formula-verify verify --algo ecdsa-p384 --in msg.bin --sig ec384.sig --pub ec384.pub --impl formula)

run_expect_failure(ec-modified-message verify --algo ecdsa-p256 --in msg2.bin --sig ec.sig --pub ec.pub)
run_expect_failure(rsa-modified-message verify --algo rsa-pss-3072 --in msg2.bin --sig rsa.sig --pub rsa.pub)
run_expect_failure(wrong-algorithm sign --algo rsa-pss-3072 --in msg.bin --priv ec.priv --out wrong.sig)
run_expect_failure(wrong-hash sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --hash sha1 --out wrong.sig)
run_expect_failure(p384-wrong-hash sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --hash sha256 --out wrong.sig)
run_expect_failure(unknown-algorithm keygen --algo ecdsa-p521 --pub p.pub --priv p.priv)

file(WRITE "${WORK_DIR}/batch.json" "{\"entries\":[{\"id\":\"good\",\"algo\":\"ecdsa-p256\",\"in\":\"msg.bin\",\"sig\":\"ec.sig\",\"pub\":\"ec.pub\"},{\"id\":\"bad\",\"algo\":\"ecdsa-p256\",\"in\":\"msg2.bin\",\"sig\":\"ec.sig\",\"pub\":\"ec.pub\"}]}")
run_expect_failure(batch-one-bad verify --batch batch.json)

if(DEFINED KAT)
    run_expect_success(kat --kat "${KAT}")
endif()

message(STATUS "cli_test.cmake: all Lab 5 cases passed")
