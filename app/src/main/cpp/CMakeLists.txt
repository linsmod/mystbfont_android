# Sets the minimum CMake version required for this project.
cmake_minimum_required(VERSION 3.22.1)

# Declares the project name.
project("myapplication")

# Add stb_font_c include directory
include_directories(stb_font_c .)

# Creates and names a library, sets it as either STATIC
# or SHARED, and provides the relative paths to its source code.
add_library(${CMAKE_PROJECT_NAME} SHARED
    # List C/C++ source files with relative paths to this CMakeLists.txt.
    native-lib.cpp
    stb_font_c/stb_font_cache.c
    stb_font_c/stb_font_simple.c
    stb_font_android.c
    gles2_render.c)

# Specifies libraries CMake should link to your target library.
target_link_libraries(${CMAKE_PROJECT_NAME}
    # List libraries link to the target library
    android
    log
    jnigraphics
    GLESv2  # OpenGL ES 2.0
    m) # Link math library for stb_truetype
