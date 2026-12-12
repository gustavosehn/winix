ccflags-y += -std=c++17 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-stack-protector -fno-pic -fomit-frame-pointer -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -O2

wx-y := core/wx_core.o \
	core/wx_line.o \
	core/wx_container.o \
	core/backend/wx_raster.o \
	core/backend/gradient/wx_gradient.o \
	core/backend/shadow/wx_shadow.o \
	core/properties/wx_properties.o \
	compositor/globals.o \
	compositor/wx_compositor.o \
	material/rectangle/wx_rectangle.o \
	material/circle/wx_circle.o \
	material/triangle/wx_triangle.o \
	material/hexagon/wx_hexagon.o \
	material/image/wx_image.o \
	material/image/wx_image_decode.o \
	material/text/wx_text.o \
	material/text/wx_font.o \
	lib/compat/wx_compat.o

obj-y += wx.o
