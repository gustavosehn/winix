ENTRY(_start)

SECTIONS
{
    . = 1M;

    .text : {
        KEEP(*(.multiboot))
        *(.text)
    }

    .rodata : {
        *(.rodata)
    }

    .data : {
        *(.data)
    }

    .bss 0x02000000 : {
        *(.bss)
        *(COMMON)
    }
}
