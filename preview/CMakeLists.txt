cmake_minimum_required(VERSION 3.21)
project(FrostbytePreview CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Standalone Windows app that draws the mod's menu outside of GD.
# Uses the same ImGui version as the mod (1.92.4).
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../build/_deps/imgui-src" CACHE PATH "ImGui source folder")
if (NOT EXISTS "${IMGUI_DIR}/imgui.h")
    include(FetchContent)
    FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui GIT_TAG v1.92.4)
    FetchContent_MakeAvailable(imgui)
    set(IMGUI_DIR "${imgui_SOURCE_DIR}")
endif()

add_executable(frostbyte-preview
    main.cpp
    ../src/ui/MenuUI.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(frostbyte-preview PRIVATE ../src ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_compile_definitions(frostbyte-preview PRIVATE
    NOMINMAX WIN32_LEAN_AND_MEAN
    PREVIEW_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_link_libraries(frostbyte-preview PRIVATE opengl32 windowscodecs ole32 dwmapi)
