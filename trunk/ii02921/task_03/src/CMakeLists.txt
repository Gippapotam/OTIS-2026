cmake_minimum_required(VERSION 3.14)
project(task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==========================================
# 1. ОСНОВНАЯ ПРОГРАММА
# Пути относительные — файлы лежат прямо в src/
# ==========================================
add_executable(task_03
    main.cpp
    pid_controller.cpp
    simulation.cpp
)

# ==========================================
# 2. ПОДКЛЮЧЕНИЕ GOOGLE TEST
# ==========================================
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

# ==========================================
# 3. НАСТРОЙКА ТЕСТОВ
# Пути к тестам — поднимаемся на уровень выше: ../test/
# ==========================================
enable_testing()

add_executable(task_03_tests
    ../test/test_pid.cpp
    ../test/test_models.cpp
    ../test/test_simulation.cpp
    # Переиспользуем исходники задачи в тестах
    pid_controller.cpp
    simulation.cpp
)

target_link_libraries(task_03_tests PRIVATE 
    gtest 
    gtest_main
)

# CMAKE_CURRENT_SOURCE_DIR указывает именно на папку src,
# а не на корень всего проекта
target_include_directories(task_03_tests PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME Task03Tests COMMAND task_03_tests)