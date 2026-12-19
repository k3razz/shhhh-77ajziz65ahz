cmake_minimum_required(VERSION 3.20)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/version.txt" ENGINE_VERSION LIMIT_COUNT 1)
project(FPSPrototype VERSION ${ENGINE_VERSION} LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glfw)
find_package(OpenGL REQUIRED)

add_executable(FPSPrototype src/main.cpp)
target_link_libraries(FPSPrototype PRIVATE glfw OpenGL::GL)
if(MSVC)
    target_compile_options(FPSPrototype PRIVATE /W4 /permissive-)
else()
    target_compile_options(FPSPrototype PRIVATE -Wall -Wextra -Wpedantic)
endif()
