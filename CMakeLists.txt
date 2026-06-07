# =============================================================================
# Facial BlendShape System — CMake Build Configuration
# OpenGL 4.3 Core | SSBO GPU Blending | Dear ImGui
#
# Dependencies:
#   - GLFW 3.4   (MSYS2 system package)
#   - GLM 1.0    (MSYS2 system package)
#   - Assimp 6.0 (MSYS2 system package)
#   - Dear ImGui (FetchContent from GitHub)
#
# Build:
#   cmake -B build -S .
#   cmake --build build --config Release
# =============================================================================
cmake_minimum_required(VERSION 3.20)
cmake_policy(VERSION 3.20)
project(BlendShapeFaceSystem
    VERSION 1.0.0
    DESCRIPTION "GPU-based facial BlendShape system using OpenGL 4.3 SSBO"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W3 /utf-8 /bigobj)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# =============================================================================
# System packages (MSYS2 / vcpkg / brew)
# =============================================================================
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(assimp REQUIRED)

# =============================================================================
# Dear ImGui (FetchContent — header-only + backends)
# =============================================================================
include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY  https://github.com/ocornut/imgui.git
    GIT_TAG         v1.91.0
    GIT_SHALLOW     TRUE
)
FetchContent_MakeAvailable(imgui)

# =============================================================================
# Source files
# =============================================================================
set(PROJECT_SOURCES
    src/main.cpp
    src/glad/src/glad.c
    src/Shader.cpp
    src/VertexArray.cpp
    src/ModelLoader.cpp
)

set(PROJECT_HEADERS
    src/glad/include/glad/glad.h
    src/Shader.h
    src/VertexArray.h
    src/SSBO.h
    src/Camera.h
    src/ModelLoader.h
)

set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

# =============================================================================
# Executable
# =============================================================================
add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
    ${IMGUI_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/glad/include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glm::glm
    assimp::assimp
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
elseif(APPLE)
    find_library(OPENGL_LIB OpenGL REQUIRED)
    find_library(COCOA_LIB Cocoa REQUIRED)
    find_library(IOKIT_LIB IOKit REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${OPENGL_LIB} ${COCOA_LIB} ${IOKIT_LIB})
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE
    IMGUI_IMPL_OPENGL_LOADER_GLAD
    GLFW_INCLUDE_NONE
    GLM_FORCE_RADIANS
    NOMINMAX
)

# =============================================================================
# Copy shaders to build directory
# =============================================================================
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shaders/blendshape.vert
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/blendshape.vert
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/shaders/blendshape.frag
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/blendshape.frag
    COMMENT "Copying shaders to output..."
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

message(STATUS "========================================================")
message(STATUS "  BlendShape Face System — C++20, OpenGL 4.3 SSBO")
message(STATUS "  GLFW: ${glfw3_VERSION}  GLM: ${glm_VERSION}  Assimp: ${assimp_VERSION}")
message(STATUS "========================================================")
