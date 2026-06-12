cmake_minimum_required(VERSION 3.12)
project(labwork9_tests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.1
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(scheduler_test
  test.cpp
)

target_include_directories(scheduler_test PRIVATE
  ${CMAKE_SOURCE_DIR}/lib
  ${googletest_SOURCE_DIR}/googletest/include
  ${googletest_SOURCE_DIR}/googlemock/include
)

target_link_libraries(scheduler_test PRIVATE
  gmock_main
)

include(GoogleTest)
gtest_discover_tests(scheduler_test)
