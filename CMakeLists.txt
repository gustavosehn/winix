cmake_minimum_required(VERSION 3.16)
project(winix CXX)

set(WX_SRCS
    core/wx_core.cpp
    core/wx_line.cpp
    core/wx_container.cpp
    core/backend/wx_raster.cpp
    core/backend/shadow/wx_shadow.cpp
    core/properties/wx_properties.cpp
    compositor/globals.cpp
    compositor/wx_compositor.cpp
    compositor/wx_input.cpp
    animations/wx_animation.cpp
    material/rectangle/wx_rectangle.cpp
    material/circle/wx_circle.cpp
    material/triangle/wx_triangle.cpp
    material/hexagon/wx_hexagon.cpp
    material/image/wx_image.cpp
    material/image/wx_image_decode.cpp
    material/text/wx_text.cpp
    material/text/wx_font.cpp
    lib/compat/wx_compat.cpp
)

add_library(wx_objects OBJECT ${WX_SRCS})
target_include_directories(wx_objects PUBLIC api/c compositor core)
target_compile_features(wx_objects PRIVATE cxx_std_17)
target_compile_options(wx_objects PRIVATE -fno-exceptions -fno-rtti -fno-threadsafe-statics -Wall -Wextra)

find_program(WX_LD NAMES ld i686-elf-ld REQUIRED)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/wx.o
    COMMAND_EXPAND_LISTS
    COMMAND ${WX_LD} -r -o ${CMAKE_CURRENT_BINARY_DIR}/wx.o $<TARGET_OBJECTS:wx_objects>
    DEPENDS wx_objects
    COMMENT "Linking wx.o"
)

add_custom_target(wx_giant ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/wx.o)
