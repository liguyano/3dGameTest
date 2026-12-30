cmake_minimum_required(VERSION 3.20)
project(3dGameTest LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Locate the local prebuilt MinGW SDK, matching the compiler architecture.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(SDL3_MINGW_ARCH x86_64-w64-mingw32)
else()
    set(SDL3_MINGW_ARCH i686-w64-mingw32)
endif()
set(SDL3_BUNDLED_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/SDL3-3.4.2/${SDL3_MINGW_ARCH}")
if(WIN32 AND EXISTS "${SDL3_BUNDLED_PREFIX}/lib/cmake/SDL3/SDL3Config.cmake")
    list(PREPEND CMAKE_PREFIX_PATH "${SDL3_BUNDLED_PREFIX}")
    message(STATUS "Using local SDL3: ${SDL3_BUNDLED_PREFIX}")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SDL3-3.4.2/CMakeLists.txt")
    add_subdirectory(SDL3-3.4.2 EXCLUDE_FROM_ALL)
else()
    find_package(SDL3 CONFIG QUIET)
endif()
if(NOT TARGET SDL3::SDL3)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SDL3 QUIET IMPORTED_TARGET sdl3)
        if(TARGET PkgConfig::SDL3)
            add_library(SDL3::SDL3 ALIAS PkgConfig::SDL3)
        endif()
    endif()
endif()
if(NOT TARGET SDL3::SDL3)
    message(FATAL_ERROR "SDL3 not found. Expected SDL3Config.cmake under ${SDL3_BUNDLED_PREFIX}/lib/cmake/SDL3")
endif()
if(NOT WIN32)
    message(FATAL_ERROR "This SDL_GPU test currently targets Windows Direct3D 12.")
endif()
add_executable(3dGameTest
    src/main.cpp
    src/game.cpp
    src/player.cpp
    src/scene.cpp
    src/furniture.cpp
    src/world.cpp
    src/geometry.cpp
    src/ballistics.cpp
    src/livestock.cpp
    src/combat.cpp
    src/fish.cpp
)
target_compile_definitions(3dGameTest PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(3dGameTest PRIVATE SDL3::SDL3)
if(WIN32 AND EXISTS "${SDL3_BUNDLED_PREFIX}/bin/SDL3.dll")
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_BUNDLED_PREFIX}/bin/SDL3.dll"
        "$<TARGET_FILE_DIR:3dGameTest>"
        COMMENT "Copying SDL3.dll to game output directory"
        VERBATIM)
elseif(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:3dGameTest>
        VERBATIM)
endif()


# Local SDL3_image 3.4.8 SDK (prebuilt MinGW package or source tree).
set(IMAGE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/SDL3_image-3.4.8")
set(IMAGE_PREFIX "${IMAGE_ROOT}/${SDL3_MINGW_ARCH}")
list(PREPEND CMAKE_PREFIX_PATH "${IMAGE_PREFIX}" "${IMAGE_ROOT}")
if(EXISTS "${IMAGE_ROOT}/CMakeLists.txt" AND NOT EXISTS "${IMAGE_PREFIX}/lib/cmake/SDL3_image/SDL3_imageConfig.cmake")
    set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
    add_subdirectory("${IMAGE_ROOT}" EXCLUDE_FROM_ALL)
else()
    find_package(SDL3_image CONFIG REQUIRED)
endif()
target_link_libraries(3dGameTest PRIVATE SDL3_image::SDL3_image comdlg32)
file(GLOB IMAGE_RUNTIME_DLLS "${IMAGE_PREFIX}/bin/*.dll" "${IMAGE_ROOT}/bin/*.dll")
foreach(dll IN LISTS IMAGE_RUNTIME_DLLS)
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${dll}" "$<TARGET_FILE_DIR:3dGameTest>" VERBATIM)
endforeach()
if(TARGET SDL3_image::SDL3_image-shared)
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:SDL3_image::SDL3_image-shared>" "$<TARGET_FILE_DIR:3dGameTest>" VERBATIM)
endif()

# Header-only glTF parser. Prefer a locally supplied header, otherwise fetch v1.15.
set(CGLTF_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf")
if(NOT EXISTS "${CGLTF_INCLUDE_DIR}/cgltf.h")
    include(FetchContent)
    FetchContent_Declare(cgltf
        GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
        GIT_TAG v1.15
        GIT_SHALLOW TRUE)
    FetchContent_GetProperties(cgltf)
    if(NOT cgltf_POPULATED)
        FetchContent_Populate(cgltf)
    endif()
    set(CGLTF_INCLUDE_DIR "${cgltf_SOURCE_DIR}")
endif()
target_include_directories(3dGameTest PRIVATE "${CGLTF_INCLUDE_DIR}")
# Build a host-side tool that packs assets/ plus optional build/house-stage/assets into game.pak.
add_executable(asset_packer tools/asset_packer.cpp)
target_compile_features(asset_packer PRIVATE cxx_std_17)
set_target_properties(asset_packer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
add_dependencies(3dGameTest asset_packer)
# Re-run the post-link packer when an asset changes without a C++ edit.
file(GLOB_RECURSE GAME_PACK_INPUTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/*")
set_property(TARGET 3dGameTest APPEND PROPERTY LINK_DEPENDS "${GAME_PACK_INPUTS}")

option(GAME_COPY_LOOSE_ASSETS "Also copy loose assets beside the executable (development fallback)" OFF)
add_custom_command(TARGET 3dGameTest POST_BUILD
    COMMAND $<TARGET_FILE:asset_packer>
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:3dGameTest>/game.pak"
        "${CMAKE_BINARY_DIR}/house-stage/assets"
    COMMENT "Packing base and house-stage assets into game.pak"
    VERBATIM)
if(GAME_COPY_LOOSE_ASSETS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:3dGameTest>/assets"
        COMMENT "Copying loose assets for development fallback"
        VERBATIM)
endif()

# Local SDL3_ttf MinGW SDK (or source tree).
set(TTF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/SDL3_ttf-3.2.2")
set(TTF_PREFIX "${TTF_ROOT}/${SDL3_MINGW_ARCH}")
list(PREPEND CMAKE_PREFIX_PATH "${TTF_PREFIX}" "${TTF_ROOT}")
if(EXISTS "${TTF_ROOT}/CMakeLists.txt" AND NOT EXISTS "${TTF_PREFIX}/lib/cmake/SDL3_ttf/SDL3_ttfConfig.cmake")
    add_subdirectory("${TTF_ROOT}" EXCLUDE_FROM_ALL)
else()
    find_package(SDL3_ttf CONFIG REQUIRED)
endif()
target_link_libraries(3dGameTest PRIVATE SDL3_ttf::SDL3_ttf)
# Copy SDK runtime dependencies, including FreeType/HarfBuzz when supplied.
file(GLOB TTF_RUNTIME_DLLS "${TTF_PREFIX}/bin/*.dll" "${TTF_ROOT}/bin/*.dll")
foreach(dll IN LISTS TTF_RUNTIME_DLLS)
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${dll}" "$<TARGET_FILE_DIR:3dGameTest>" VERBATIM)
endforeach()
if(TARGET SDL3_ttf::SDL3_ttf-shared)
    add_custom_command(TARGET 3dGameTest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:SDL3_ttf::SDL3_ttf-shared>" "$<TARGET_FILE_DIR:3dGameTest>" VERBATIM)
endif()
# Let the game discover user-supplied fonts in the SDK directory at runtime.
target_compile_definitions(3dGameTest PRIVATE GAME_TTF_ROOT="${TTF_ROOT}")
