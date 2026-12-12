WX_DIR := ../..
CXX := i686-elf-g++
LD := i686-elf-ld
NASM := nasm
QEMU := qemu-system-i386
FONT_FILE ?= C:\Windows\Fonts\arial.ttf

CXXFLAGS := -std=c++17 -m32 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -O2 -Wall -Wextra -I$(WX_DIR)/api/c -I$(WX_DIR)/compositor

ifeq ($(OS),Windows_NT)
RM := del /q
COPY_CMD := copy /y
else
RM := rm -f
COPY_CMD := cp
endif

all: labels.elf

$(WX_DIR)/build/32/wx.o:
	$(MAKE) -C $(WX_DIR) ARCH=32

boot.o: boot.asm
	$(NASM) -f elf32 boot.asm -o boot.o

kernel.o: kernel.cpp
	$(CXX) $(CXXFLAGS) -c kernel.cpp -o kernel.o

font.ttf:
	$(COPY_CMD) "$(FONT_FILE)" font.ttf

font_data.o: font_data.asm font.ttf
	$(NASM) -f elf32 font_data.asm -o font_data.o

labels.elf: boot.o kernel.o font_data.o $(WX_DIR)/build/32/wx.o
	$(LD) --gc-sections -T linker.ld -o labels.elf boot.o kernel.o font_data.o $(WX_DIR)/build/32/wx.o

run: labels.elf
	$(QEMU) -m 64 -vga std -display sdl -kernel labels.elf

clean:
	-$(RM) boot.o kernel.o font_data.o font.ttf labels.elf

.PHONY: all run clean
