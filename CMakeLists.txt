cmake_minimum_required(VERSION 3.21)
project(TeamTasks LANGUAGES CXX)

option(BUILD_GUI "Build the Qt Widgets application" ON)
option(BUILD_TESTING "Build the Google Test suite" OFF)

add_library(TeamTasksCore STATIC Task.cpp TaskManager.cpp Storage.cpp)
target_compile_features(TeamTasksCore PUBLIC cxx_std_17)
target_include_directories(TeamTasksCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(TeamTasksCore PUBLIC /utf-8)
endif()

if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    qt_add_executable(TeamTasks WIN32 QtMain.cpp)
    target_link_libraries(TeamTasks PRIVATE TeamTasksCore Qt6::Widgets)
    set_target_properties(TeamTasks PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()

if(BUILD_TESTING)
    enable_testing()
    find_package(GTest 1.14 CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        FetchContent_Declare(googletest
            URL https://codeload.github.com/google/googletest/zip/refs/tags/v1.17.0
            URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(TeamTasksTests tests/TaskManagerTests.cpp tests/StorageTests.cpp)
    target_link_libraries(TeamTasksTests PRIVATE TeamTasksCore GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(TeamTasksTests)
endif()