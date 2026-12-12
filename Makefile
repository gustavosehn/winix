ARCH ?= 32

ifeq ($(ARCH),64)
CXX := g++
LD := ld
ARCH_FLAGS := -m64 -Ilib/compat
else
CXX := i686-elf-g++
LD := i686-elf-ld
ARCH_FLAGS := -m32 -Ilib/compat -DWINIX_USE_COMPAT_STUBS
endif

ifeq ($(OS),Windows_NT)
RM := del /q
MKDIR_BUILD := mkdir build
MKDIR_ARCH = mkdir $(subst /,\\,$(BUILD_DIR))
CLEAN_FILES = $(subst /,\\,$(OBJS) $(WX_O))
else
RM := rm -f
MKDIR_BUILD := mkdir -p build
MKDIR_ARCH = mkdir -p $(BUILD_DIR)
CLEAN_FILES = $(OBJS) $(WX_O)
endif

BUILD_DIR := build/$(ARCH)

CXXFLAGS := -std=c++17 $(ARCH_FLAGS) -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-stack-protector -fno-pic -fomit-frame-pointer -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -nostdlib -O2 -Wall -Wextra -Iapi/c -Iapi/cpp -Icore -Icore/backend -Icompositor

PROFILE ?= 0

ifeq ($(PROFILE),1)
CXXFLAGS += -DWX_PROFILE=1
endif

SRCS := core/wx_core.cpp \
	core/wx_line.cpp \
	core/wx_container.cpp \
	core/backend/wx_raster.cpp \
	core/backend/gradient/wx_gradient.cpp \
	core/backend/shadow/wx_shadow.cpp \
	core/properties/wx_properties.cpp \
	compositor/globals.cpp \
	compositor/wx_compositor.cpp \
	material/rectangle/wx_rectangle.cpp \
	material/circle/wx_circle.cpp \
	material/triangle/wx_triangle.cpp \
	material/hexagon/wx_hexagon.cpp \
	material/image/wx_image.cpp \
	material/image/wx_image_decode.cpp \
	material/text/wx_text.cpp \
	material/text/wx_font.cpp

ifeq ($(ARCH),32)
SRCS += lib/compat/wx_compat.cpp
endif

VPATH := core core/backend core/backend/gradient core/backend/shadow core/properties compositor material/rectangle material/circle material/triangle material/hexagon material/image material/text lib/compat

OBJS := $(addprefix $(BUILD_DIR)/,$(notdir $(SRCS:.cpp=.o)))
WX_O := $(BUILD_DIR)/wx.o

all: $(WX_O)

$(BUILD_DIR):
	-$(MKDIR_BUILD)
	-$(MKDIR_ARCH)

$(WX_O): $(OBJS) | $(BUILD_DIR)
	$(LD) -r -o $@ $(OBJS)

$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	-$(RM) $(CLEAN_FILES)

.PHONY: all clean
