cmake_minimum_required(VERSION 3.15)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
project(ii02918_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Doxygen
find_package(Doxygen)

# Google Test
include(FetchContent)
FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Основная программа
add_executable(ii02918_task_03
    src/main.cpp
    src/PIDController.cpp
    src/DynamicModel.h
    src/StateDelayModel.h
    src/SaturationModel.h
    src/QuadraticDecayODE.h
    src/SignalGenerator.h
    src/StabilityAnalyzer.h
    src/Simulation.h
    src/Simulation.cpp
)

# --- Тесты ---
add_executable(run_tests
    test/tests.cpp
    src/PIDController.cpp
    src/PIDController.h
)
target_include_directories(run_tests PRIVATE src)
target_link_libraries(run_tests PRIVATE GTest::gtest_main)
# (Тесты и Doxygen добавим позже)