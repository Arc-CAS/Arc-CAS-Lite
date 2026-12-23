ENTRY(Reset_Handler)
_stack_base = ORIGIN(STACK);
_estack = ORIGIN(STACK) + LENGTH(STACK);
_heap_start = ORIGIN(HEAP);
_heap_end = ORIGIN(HEAP) + LENGTH(HEAP);
SECTIONS {
    .vectors : { KEEP(*(.vectors)) } > VECTORS
    .text : {
        *(.text .text.*) *(.rodata .rodata.*)
        KEEP(*(.init)) KEEP(*(.fini))
        . = ALIGN(4);
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array))
        PROVIDE_HIDDEN(__init_array_end = .);
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array))
        PROVIDE_HIDDEN(__fini_array_end = .);
    } > ROM
    .ARM.extab : { *(.ARM.extab*) } > ROM
    .ARM.exidx : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; } > ROM
    .data : {
        . = ALIGN(8); _sdata = .;
        *(.data .data.* .ramfunc .ramfunc.*)
        . = ALIGN(8); _edata = .;
    } > RAM AT > ROM
    _sidata = LOADADDR(.data);
    .bss (NOLOAD) : {
        . = ALIGN(8); _sbss = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(8); _ebss = .;
    } > RAM
    /DISCARD/ : { *(.comment .note* .eh_frame*) }
}
ASSERT(SIZEOF(.vectors)==64, "unexpected vector count")
ASSERT((_estack & 7)==0, "misaligned MSP")
