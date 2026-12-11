WX_DIR := ../..
CXX := i686-elf-g++
LD := i686-elf-ld
NASM := nasm
QEMU := qemu-system-i386

CXXFLAGS := -std=c++17 -m32 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -O2 -Wall -Wextra -I$(WX_DIR)/api/c -I$(WX_DIR)/compositor

ifeq ($(OS),Windows_NT)
RM := del /q
else
RM := rm -f
endif

all: labels.elf

$(WX_DIR)/build/32/wx.o:
	$(MAKE) -C $(WX_DIR) ARCH=32

boot.o: boot.asm
	$(NASM) -f elf32 boot.asm -o boot.o

kernel.o: kernel.cpp
	$(CXX) $(CXXFLAGS) -c kernel.cpp -o kernel.o

labels.elf: boot.o kernel.o $(WX_DIR)/build/32/wx.o
	$(LD) -T linker.ld -o labels.elf boot.o kernel.o $(WX_DIR)/build/32/wx.o

run: labels.elf
	$(QEMU) -m 64 -vga std -kernel labels.elf

clean:
	-$(RM) boot.o kernel.o labels.elf

.PHONY: all run clean
