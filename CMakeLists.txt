cmake_minimum_required(VERSION 3.20)
project(3dGameTest LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SDL3-3.4.2/CMakeLists.txt")
    add_subdirectory(SDL3-3.4.2 EXCLUDE_FROM_ALL)
else()
    find_package(SDL3 CONFIG REQUIRED)
endif()
find_package(OpenGL REQUIRED)
add_executable(3dGameTest src/main.cpp)
target_link_libraries(3dGameTest PRIVATE SDL3::SDL3 OpenGL::GL)
if(WIN32)
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:3dGameTest>
        VERBATIM)
endif()
