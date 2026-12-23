ENTRY(Init)
PHDRS { Loader PT_LOAD; Info PT_LOAD; }
MEMORY { SRAM (rwx) : ORIGIN = 0x24000004, LENGTH = 64K - 4 }
SECTIONS {
    .text : { *(.text*) *(.rodata*) *(.data*) } > SRAM :Loader
    .Dev_info : { KEEP(*(.Dev_info)) } > SRAM :Info
    /DISCARD/ : { *(.ARM.exidx* .ARM.extab* .comment .note*) }
}
