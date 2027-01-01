cmake_minimum_required(VERSION 3.16)
project(CreditCardRecordMatching LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()
add_executable(CreditCardRecordMatching_TDD
 tests/CreditCardRecordMatching_TDD.cpp src/MatchingAlgorithms.cpp src/SyntheticData.cpp)
target_include_directories(CreditCardRecordMatching_TDD PRIVATE src external)
add_test(NAME CreditCardRecordMatchingTests COMMAND CreditCardRecordMatching_TDD)
add_executable(CreditCardRecordMatching_Benchmark
 src/main.cpp src/MatchingAlgorithms.cpp src/SyntheticData.cpp)
target_include_directories(CreditCardRecordMatching_Benchmark PRIVATE src)
