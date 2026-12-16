# Google Test 1.17.0, только исходники, заголовки, CMake и лицензия.
# https://github.com/google/googletest/releases/tag/v1.17.0
include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
    URL "${CMAKE_CURRENT_SOURCE_DIR}/googletest-1.17.0-src.zip"
    URL_HASH SHA256=e1f239a4b558b66674821ffddb7e8930ab88d3770866bb2915c1efe04a8dd4da)
FetchContent_MakeAvailable(googletest)

add_executable(ii02920_task03_tests test_pid.cpp)
target_link_libraries(ii02920_task03_tests PRIVATE ii02920_task03_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(ii02920_task03_tests DISCOVERY_MODE PRE_TEST)
