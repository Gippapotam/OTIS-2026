cmake_minimum_required(VERSION 3.10)
project(task_01_ii02925 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(task_01_ii02925
    main.cpp
    Model.h
    Model1_8.h
    Model2_10.h
    Model3_2.h
)

add_custom_command(
    TARGET task_01_ii02925 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
    "$<TARGET_FILE_DIR:task_01_ii02925>/plot.py"
)