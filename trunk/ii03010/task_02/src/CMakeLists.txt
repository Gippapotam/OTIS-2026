add_library(ii03010_task_02_core STATIC models.cpp plot.cpp)
target_compile_features(ii03010_task_02_core PUBLIC cxx_std_17)
target_include_directories(ii03010_task_02_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(ii03010_task_02 main.cpp)
target_link_libraries(ii03010_task_02 PRIVATE ii03010_task_02_core)
if(WIN32)
    target_link_libraries(ii03010_task_02 PRIVATE shell32)
endif()
target_compile_definitions(ii03010_task_02 PRIVATE
    OTIS_PLOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../build")
