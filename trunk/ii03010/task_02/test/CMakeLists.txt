include(FetchContent)
if(MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "Use the shared CRT for Google Test" FORCE)
endif()
set(INSTALL_GTEST OFF CACHE BOOL "Install Google Test" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "Build Google Mock" FORCE)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG 52eb8108c5bdec04579160ae17225d66034bd723
)
FetchContent_MakeAvailable(googletest)

add_executable(ii03010_task_02_tests tests.cpp)
target_link_libraries(ii03010_task_02_tests PRIVATE ii03010_task_02_core GTest::gtest_main)
if(MSVC)
    target_link_options(ii03010_task_02_tests PRIVATE /PROFILE /INCREMENTAL:NO)
endif()

include(GoogleTest)
gtest_discover_tests(ii03010_task_02_tests NO_PRETTY_VALUES)
