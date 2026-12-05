cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(FrostbyteMenu VERSION 1.0.0)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Define GEODE_SDK in your environment.")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME})

# Lite build for slower PCs: no background blur, and no hacks that add work
# every frame. Build it in its own folder:
#   cmake -S . -B build-lite -DFROSTBYTE_LITE=ON -DGEODE_DONT_INSTALL_MODS=ON
option(FROSTBYTE_LITE "Build the Lite version" OFF)
if (FROSTBYTE_LITE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE FROSTBYTE_LITE)
endif()

# ImGui, drawn on top of GD. Hook late so the menu sits above everything.
set(IMGUI_HOOK_EARLY OFF CACHE BOOL "" FORCE)
CPMAddPackage("gh:matcool/gd-imgui-cocos#934958c68b1f050a8976d893584fa71368c1df1f")
target_link_libraries(${PROJECT_NAME} imgui-cocos)
