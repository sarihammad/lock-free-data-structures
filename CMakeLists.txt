cmake_minimum_required(VERSION 3.20)
project(lfds LANGUAGES CXX)

option(LFDS_BUILD_TESTS "Build tests" ON)
option(LFDS_BUILD_BENCH "Build benchmarks" ON)
option(LFDS_BUILD_EXAMPLES "Build examples" ON)
option(LFDS_SANITIZE_ADDRESS "Enable ASan" OFF)
option(LFDS_SANITIZE_UNDEFINED "Enable UBSan" OFF)
option(LFDS_SANITIZE_THREAD "Enable TSan" OFF)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(lfds INTERFACE)
add_library(lfds::lfds ALIAS lfds)

target_include_directories(lfds INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/lfds/include>
  $<INSTALL_INTERFACE:include>
)

target_compile_features(lfds INTERFACE cxx_std_23)

if (LFDS_SANITIZE_ADDRESS)
  target_compile_options(lfds INTERFACE -fsanitize=address)
  target_link_options(lfds INTERFACE -fsanitize=address)
endif()
if (LFDS_SANITIZE_UNDEFINED)
  target_compile_options(lfds INTERFACE -fsanitize=undefined)
  target_link_options(lfds INTERFACE -fsanitize=undefined)
endif()
if (LFDS_SANITIZE_THREAD)
  target_compile_options(lfds INTERFACE -fsanitize=thread)
  target_link_options(lfds INTERFACE -fsanitize=thread)
endif()

if (LFDS_BUILD_TESTS)
  enable_testing()
  add_executable(test_spsc lfds/tests/test_spsc.cpp)
  target_link_libraries(test_spsc PRIVATE lfds::lfds)
  add_test(NAME test_spsc COMMAND test_spsc)

  add_executable(test_mpsc lfds/tests/test_mpsc.cpp)
  target_link_libraries(test_mpsc PRIVATE lfds::lfds)
  add_test(NAME test_mpsc COMMAND test_mpsc)

  add_executable(test_mpmc lfds/tests/test_mpmc.cpp)
  target_link_libraries(test_mpmc PRIVATE lfds::lfds)
  add_test(NAME test_mpmc COMMAND test_mpmc)

  add_executable(test_stack lfds/tests/test_stack.cpp)
  target_link_libraries(test_stack PRIVATE lfds::lfds)
  add_test(NAME test_stack COMMAND test_stack)

  add_executable(test_reclamation lfds/tests/test_reclamation.cpp)
  target_link_libraries(test_reclamation PRIVATE lfds::lfds)
  add_test(NAME test_reclamation COMMAND test_reclamation)

  add_executable(test_pool lfds/tests/test_pool.cpp)
  target_link_libraries(test_pool PRIVATE lfds::lfds)
  add_test(NAME test_pool COMMAND test_pool)
endif()

if (LFDS_BUILD_BENCH)
  add_executable(bench_spsc lfds/bench/bench_spsc.cpp)
  target_link_libraries(bench_spsc PRIVATE lfds::lfds)

  add_executable(bench_mpsc lfds/bench/bench_mpsc.cpp)
  target_link_libraries(bench_mpsc PRIVATE lfds::lfds)

  add_executable(bench_mpmc lfds/bench/bench_mpmc.cpp)
  target_link_libraries(bench_mpmc PRIVATE lfds::lfds)

  add_executable(bench_stack lfds/bench/bench_stack.cpp)
  target_link_libraries(bench_stack PRIVATE lfds::lfds)

  add_executable(bench_pool lfds/bench/bench_pool.cpp)
  target_link_libraries(bench_pool PRIVATE lfds::lfds)

  add_executable(bench_vs_mutex lfds/bench/bench_vs_mutex.cpp)
  target_link_libraries(bench_vs_mutex PRIVATE lfds::lfds)

  add_executable(bench_reclamation lfds/bench/bench_reclamation.cpp)
  target_link_libraries(bench_reclamation PRIVATE lfds::lfds)
endif()

if (LFDS_BUILD_EXAMPLES)
  add_executable(demo_pipeline lfds/examples/demo_pipeline.cpp)
  target_link_libraries(demo_pipeline PRIVATE lfds::lfds)

  add_executable(demo_pool lfds/examples/demo_pool.cpp)
  target_link_libraries(demo_pool PRIVATE lfds::lfds)
endif()
