cmake_minimum_required(VERSION 3.16)
project(winix_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(WX_SRCS
    core/wx_core.cpp
    core/wx_line.cpp
    core/wx_container.cpp
    core/backend/wx_raster.cpp
    core/backend/gradient/wx_gradient.cpp
    core/backend/shadow/wx_shadow.cpp
    core/properties/wx_properties.cpp
    compositor/globals.cpp
    compositor/wx_compositor.cpp
    material/rectangle/wx_rectangle.cpp
    material/circle/wx_circle.cpp
    material/triangle/wx_triangle.cpp
    material/hexagon/wx_hexagon.cpp
    material/image/wx_image.cpp
    material/image/wx_image_decode.cpp
    material/text/wx_text.cpp
    material/text/wx_font.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "Generic")
    list(APPEND WX_SRCS lib/compat/wx_compat.cpp)
endif()

add_library(wx_objects OBJECT ${WX_SRCS})
target_include_directories(wx_objects PRIVATE api/c api/cpp core core/backend compositor lib/compat)
target_compile_options(wx_objects PRIVATE -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-stack-protector -fno-pic -fomit-frame-pointer -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -nostdlib -O2 -Wall -Wextra)

option(WX_PROFILE "Enable rdtsc frame profiling" OFF)
if(WX_PROFILE)
    target_compile_definitions(wx_objects PRIVATE WX_PROFILE=1)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Generic")
    target_compile_definitions(wx_objects PRIVATE WINIX_USE_COMPAT_STUBS)
endif()

find_program(WX_LD NAMES ld i686-elf-ld)
if(WX_LD)
    file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/wx_link.cmake CONTENT "execute_process(COMMAND ${WX_LD} -r -o ${CMAKE_BINARY_DIR}/wx.o $<TARGET_OBJECTS:wx_objects> COMMAND_ERROR_IS_FATAL ANY)\n")
    add_custom_command(
        OUTPUT ${CMAKE_BINARY_DIR}/wx.o
        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/wx_link.cmake
        DEPENDS wx_objects
    )
    add_custom_target(wx_giant ALL DEPENDS ${CMAKE_BINARY_DIR}/wx.o)
endif()
