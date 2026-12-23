OUTPUT_ARCH(m68k)
SECTIONS{.text 0x00FF0000:{*(.entry) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4);} .bss :{*(.bss*) *(COMMON)} /DISCARD/ :{*(.comment)}}
