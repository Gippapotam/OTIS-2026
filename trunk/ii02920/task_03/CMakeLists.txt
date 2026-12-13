cmake_minimum_required(VERSION 3.16)
project(ii02920_task03 LANGUAGES CXX)

add_subdirectory(src)
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(test)
endif()
