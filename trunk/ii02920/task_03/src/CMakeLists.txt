# Общий CMake репозитория подключает только папку src.
add_library(ii02920_task03_core simulation.cpp)
target_compile_features(ii02920_task03_core PUBLIC cxx_std_17)
target_include_directories(ii02920_task03_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(ii02920_task03 main.cpp)
target_link_libraries(ii02920_task03 PRIVATE ii02920_task03_core)
