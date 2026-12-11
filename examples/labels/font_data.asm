section .rodata
global font_data
global font_data_end

font_data:
    incbin "font.ttf"
font_data_end:
