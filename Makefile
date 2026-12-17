ARCH ?= 32

SRCS := core/wx_core.cpp \
	core/wx_line.cpp \
	core/wx_container.cpp \
	core/backend/wx_raster.cpp \
	core/backend/shadow/wx_shadow.cpp \
	core/properties/wx_properties.cpp \
	compositor/globals.cpp \
	compositor/wx_compositor.cpp \
	compositor/wx_input.cpp \
	animations/wx_animation.cpp \
	material/rectangle/wx_rectangle.cpp \
	material/circle/wx_circle.cpp \
	material/triangle/wx_triangle.cpp \
	material/hexagon/wx_hexagon.cpp \
	material/image/wx_image.cpp \
	material/image/wx_image_decode.cpp \
	material/text/wx_text.cpp \
	material/text/wx_font.cpp \
	lib/compat/wx_compat.cpp

VPATH := core core/backend core/backend/shadow core/properties compositor animations material/rectangle material/circle material/triangle material/hexagon material/image material/text lib/compat

ifeq ($(ARCH),64)
CXX := g++
LD := ld
BUILD := build/64
CXXFLAGS := -std=c++17 -O2 -fno-exceptions -fno-rtti -fno-threadsafe-statics -Wall -Wextra -Iapi/c -Icompositor -Icore
else
CXX := i686-elf-g++
LD := i686-elf-ld
BUILD := build/32
CXXFLAGS := -std=c++17 -m32 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib -O2 -Wall -Wextra -DWINIX_USE_COMPAT_STUBS -Iapi/c -Icompositor -Icore -Ilib/compat
endif

BUILD_WIN := $(subst /,\\,$(BUILD))

ifeq ($(OS),Windows_NT)
MKDIR_CMD := if not exist $(BUILD_WIN) mkdir $(BUILD_WIN)
CLEAN_CMD := if exist $(BUILD_WIN) del /q $(BUILD_WIN)\*.o & if exist $(BUILD_WIN) rmdir $(BUILD_WIN)
else
MKDIR_CMD := mkdir -p $(BUILD)
CLEAN_CMD := rm -rf $(BUILD)
endif

OBJS := $(addprefix $(BUILD)/,$(notdir $(SRCS:.cpp=.o)))

all: $(BUILD)/wx.o

$(BUILD)/%.o: %.cpp
	$(MKDIR_CMD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/wx.o: $(OBJS)
	$(LD) -r -o $@ $^

clean:
	-$(CLEAN_CMD)

.PHONY: all clean
