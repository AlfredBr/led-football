# CMakeLists.txt for LED Handheld Football
#
# Build instructions:
#   mkdir build
#   cd build
#   cmake ..
#   cmake --build .
#
# On Windows with vcpkg:
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg root]/scripts/buildsystems/vcpkg.cmake
#
# Or manually specify raylib location:
#   cmake .. -DRAYLIB_DIR=/path/to/raylib

cmake_minimum_required(VERSION 3.10)
project(led_football C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Source files
set(SOURCES
    main.c
    game.c
    render.c
    sound.c
)

# Header files
set(HEADERS
    game.h
    render.h
    sound.h
)

# Create executable
add_executable(led_football ${SOURCES} ${HEADERS})

# Find raylib
find_package(raylib CONFIG QUIET)

if(raylib_FOUND)
    target_link_libraries(led_football raylib)
else()
    # Try pkg-config as fallback
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(RAYLIB QUIET raylib)
        if(RAYLIB_FOUND)
            target_include_directories(led_football PRIVATE ${RAYLIB_INCLUDE_DIRS})
            target_link_libraries(led_football ${RAYLIB_LIBRARIES})
        endif()
    endif()

    if(NOT RAYLIB_FOUND)
        # Manual configuration - user must have raylib installed
        message(STATUS "raylib not found via cmake or pkg-config")
        message(STATUS "Assuming raylib is in system paths or specify -DRAYLIB_DIR")

        if(DEFINED RAYLIB_DIR)
            target_include_directories(led_football PRIVATE ${RAYLIB_DIR}/include)
            target_link_directories(led_football PRIVATE ${RAYLIB_DIR}/lib)
        endif()

        target_link_libraries(led_football raylib)
    endif()
endif()

# Platform-specific libraries
if(WIN32)
    target_link_libraries(led_football opengl32 gdi32 winmm)
elseif(APPLE)
    find_library(COCOA_FRAMEWORK Cocoa)
    find_library(IOKIT_FRAMEWORK IOKit)
    find_library(OPENGL_FRAMEWORK OpenGL)
    target_link_libraries(led_football ${COCOA_FRAMEWORK} ${IOKIT_FRAMEWORK} ${OPENGL_FRAMEWORK})
else()
    # Linux
    target_link_libraries(led_football GL m pthread dl rt X11)
endif()

# Compiler warnings
if(MSVC)
    target_compile_options(led_football PRIVATE /W4)
else()
    target_compile_options(led_football PRIVATE -Wall -Wextra -pedantic)
endif()

# Install target
install(TARGETS led_football RUNTIME DESTINATION bin)
