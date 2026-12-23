ENTRY(Boot)
MEMORY { FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 128K }
SECTIONS {
    .boot : { KEEP(*(.vectors)) *(.text*) *(.rodata*) } > FLASH
    /DISCARD/ : { *(.ARM.exidx* .ARM.extab* .comment .note*) }
}
