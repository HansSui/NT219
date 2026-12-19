# CMake generated Testfile for 
# Source directory: /home/han-sui/Downloads/NT219/lab06
# Build directory: /home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(mldsa "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/test_mldsa")
set_tests_properties(mldsa PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;78;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
add_test(mlkem "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/test_mlkem")
set_tests_properties(mlkem PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;78;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
add_test(pqcert "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/test_pqcert")
set_tests_properties(pqcert PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;78;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
add_test(formula "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/test_formula")
set_tests_properties(formula PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;78;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
add_test(negative "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/test_negative")
set_tests_properties(negative PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;78;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
add_test(kat "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/pqtool" "--kat" "/home/han-sui/Downloads/NT219/lab06/kat/pq_vectors.json")
set_tests_properties(kat PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;81;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
add_test(cli "/home/han-sui/Downloads/NT219/lab06/tests/cli_test.sh" "/home/han-sui/Downloads/NT219/lab06/build/ubuntu-gcc/pqtool")
set_tests_properties(cli PROPERTIES  _BACKTRACE_TRIPLES "/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;89;add_test;/home/han-sui/Downloads/NT219/lab06/CMakeLists.txt;0;")
