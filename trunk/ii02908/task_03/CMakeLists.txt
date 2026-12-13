cmake_minimum_required(VERSION 3.16)
project(task_03 LANGUAGES CXX)

# Стандарт C++ (GoogleTest требует минимум C++17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Подключение GoogleTest через FetchContent ---
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- Сборка исходного кода ---
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS "src/*.cpp")

# Исключаем main.cpp из библиотеки, если он существует
set(LIB_SOURCES ${SRC_FILES})
list(FILTER LIB_SOURCES EXCLUDE REGEX "src/main\\.cpp$")

# Создаем библиотеку только из исходников без main
add_library(core_lib STATIC ${LIB_SOURCES})
target_include_directories(core_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

# --- Основное приложение (если есть main.cpp) ---
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    add_executable(main_app "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    # Линкуем без gtest_main, так как main() теперь в коде
    target_link_libraries(main_app PRIVATE core_lib)
endif()

# --- Тесты ---
enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "test/*.cpp")

foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    
    # Линкуем с нашей библиотекой и GoogleTest
    target_link_libraries(${test_name} PRIVATE core_lib GTest::gtest GTest::gmock GTest::gtest_main)
    
    # Регистрируем тест в CTest
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()