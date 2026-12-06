cmake_minimum_required(VERSION 3.25)

project(AeroSim
    VERSION 0.1.0
    DESCRIPTION "2D/3D Real-Time Aerofoil Fluid Dynamics Simulator"
    LANGUAGES C CXX
)

# ------------------------------------------------------------------------------
# Global C++23 & Build Settings
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(UNIX AND NOT APPLE)
    set(OpenGL_GL_PREFERENCE GLVND)
endif()

find_package(OpenGL REQUIRED)
include(FetchContent)

# ------------------------------------------------------------------------------
# Dependencies (FetchContent)
# ------------------------------------------------------------------------------
# 1. GLFW (Windowing & OpenGL Context)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)

# 2. GLAD (OpenGL 4.3 Core Loader)
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.8
    GIT_SHALLOW TRUE
)

# 3. GLM (2D/3D Vector & Matrix Math)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)

# 4. nlohmann/json (Aerofoil & Project JSON Serialization)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)

# 5. Dear ImGui & ImPlot (UI Controls & Live Engineering Plots)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
    GIT_SHALLOW TRUE
)

FetchContent_Declare(
    implot
    GIT_REPOSITORY https://github.com/epezent/implot.git
    GIT_TAG v0.16
    GIT_SHALLOW TRUE
)

# 6. GoogleTest (Unit Testing)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(
    glfw
    glad
    glm
    nlohmann_json
    imgui
    implot
    googletest
)

# Build GLAD static library for OpenGL 4.3 Core
add_subdirectory("${glad_SOURCE_DIR}/cmake" glad_cmake)
glad_add_library(glad STATIC REPRODUCIBLE API gl:core=4.3)

# Build Dear ImGui static library (with GLFW + OpenGL3 backends)
add_library(imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_demo.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui PUBLIC
    "${imgui_SOURCE_DIR}"
    "${imgui_SOURCE_DIR}/backends"
)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)
target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLAD)

# Build ImPlot static library
add_library(implot STATIC
    "${implot_SOURCE_DIR}/implot.cpp"
    "${implot_SOURCE_DIR}/implot_items.cpp"
    "${implot_SOURCE_DIR}/implot_demo.cpp"
)
target_include_directories(implot PUBLIC "${implot_SOURCE_DIR}")
target_link_libraries(implot PUBLIC imgui)

# ------------------------------------------------------------------------------
# Project Warning Flags (Applied only to AeroSim targets)
# ------------------------------------------------------------------------------
add_library(aerosim_warnings INTERFACE)
if(MSVC)
    target_compile_options(aerosim_warnings INTERFACE /W4)
else()
    target_compile_options(aerosim_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# ------------------------------------------------------------------------------
# Target 1: aerosim_core (Headless C++23 Physics, Geometry, State & Bridge)
# ------------------------------------------------------------------------------
file(GLOB_RECURSE AEROSIM_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

if(AEROSIM_CORE_SOURCES)
    add_library(aerosim_core STATIC ${AEROSIM_CORE_SOURCES})
    target_include_directories(aerosim_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/inc")
    target_link_libraries(aerosim_core
        PUBLIC
            glm::glm
            nlohmann_json::nlohmann_json
        PRIVATE
            aerosim_warnings
    )
    target_compile_features(aerosim_core PUBLIC cxx_std_23)
else()
    message(STATUS "AeroSim: No sources in src/ yet — exposing aerosim_core as header-only interface.")
    add_library(aerosim_core INTERFACE)
    target_include_directories(aerosim_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/inc")
    target_link_libraries(aerosim_core
        INTERFACE
            glm::glm
            nlohmann_json::nlohmann_json
    )
    target_compile_features(aerosim_core INTERFACE cxx_std_23)
endif()

# ------------------------------------------------------------------------------
# Target 2: aerosim_app (GLFW + OpenGL + ImGui/ImPlot Visualizer)
# ------------------------------------------------------------------------------
file(GLOB_RECURSE AEROSIM_APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/app/src/*.cpp"
)

if(AEROSIM_APP_SOURCES)
    add_executable(aerosim_app ${AEROSIM_APP_SOURCES})
    target_include_directories(aerosim_app PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app/inc")
    target_link_libraries(aerosim_app
        PRIVATE
            aerosim_core
            glfw
            glad
            imgui
            implot
            glm::glm
            OpenGL::GL
            aerosim_warnings
    )
    target_compile_features(aerosim_app PRIVATE cxx_std_23)
else()
    message(STATUS "AeroSim: No sources in app/src/ yet — add a .cpp file (e.g. main.cpp) to build aerosim_app.")
endif()

# ------------------------------------------------------------------------------
# Target 3: aerosim_tests (GoogleTest Unit Tests)
# ------------------------------------------------------------------------------
enable_testing()
file(GLOB_RECURSE AEROSIM_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
)

if(AEROSIM_TEST_SOURCES)
    include(GoogleTest)
    add_executable(aerosim_tests ${AEROSIM_TEST_SOURCES})
    target_link_libraries(aerosim_tests
        PRIVATE
            aerosim_core
            GTest::gtest_main
            aerosim_warnings
    )
    target_compile_features(aerosim_tests PRIVATE cxx_std_23)
    gtest_discover_tests(aerosim_tests)
else()
    message(STATUS "AeroSim: No sources in tests/ yet — add a .cpp test file to build aerosim_tests.")
endif()
