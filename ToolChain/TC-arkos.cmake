# Linux AArch64. Override CMAKE_C_COMPILER and CMAKE_CXX_COMPILER for a
# versioned compiler or SDK. CMAKE_SYSROOT is optional for distro cross GCC.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc CACHE STRING "ArkOS C compiler")
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++ CACHE STRING "ArkOS C++ compiler")

if(CMAKE_SYSROOT)
    if(NOT IS_DIRECTORY "${CMAKE_SYSROOT}")
        message(FATAL_ERROR "CMAKE_SYSROOT must be an existing target root: ${CMAKE_SYSROOT}")
    endif()
elseif(NOT CMAKE_FIND_ROOT_PATH)
    # Debian/Ubuntu cross GCC already knows where to find its runtime.
    # Restrict CMake dependency searches without overriding GCC's sysroot.
    set(CMAKE_FIND_ROOT_PATH /usr/aarch64-linux-gnu)
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
