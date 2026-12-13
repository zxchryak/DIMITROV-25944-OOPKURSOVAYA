cmake_minimum_required(VERSION 3.21)
project(TeamTasks LANGUAGES CXX)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_add_executable(TeamTasks WIN32
    QtMain.cpp
    Task.cpp
    TaskManager.cpp
    Storage.cpp
)
target_compile_features(TeamTasks PRIVATE cxx_std_17)
target_link_libraries(TeamTasks PRIVATE Qt6::Widgets)
if(MSVC)
    target_compile_options(TeamTasks PRIVATE /utf-8)
endif()

set_target_properties(TeamTasks PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)