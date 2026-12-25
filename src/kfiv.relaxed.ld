ENTRY(_start)

SECTIONS
{
    _stack = 0x01F00000;
    _stack_size = 0x00100000;
    _heap_size = -1;

    . = 0x00100000;

    .text ALIGN(64) : {
        *(.text)
        *(.text.*)
    }

    .vutext ALIGN(16) : {
        *(.vutext)
    }

    .reginfo ALIGN(4) : {
        *(.reginfo)
    }

    .data ALIGN(64) : {
        *(.data)
        *(.data.*)
    }

    .vudata ALIGN(16) : {
        *(.vudata)
    }

    .rodata ALIGN(16) : {
        *(.rodata)
        *(.rodata.*)
    }

    . = ALIGN(16);
    _gp = . + 0x7FF0;

    .lit8 ALIGN(8) : {
        *(.lit8)
    }

    .lit4 ALIGN(4) : {
        *(.lit4)
    }

    .sdata ALIGN(16) : {
        *(.sdata)
        *(.sdata.*)
    }

    . = ALIGN(16);
    _fbss = .;

    .sbss (NOLOAD) : {
        *(.sbss)
        *(.scommon)
    }

    .bss ALIGN(128) (NOLOAD) : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }

    .vubss ALIGN(16) (NOLOAD) : {
        *(.vubss)
    }

    . = ALIGN(16);
    _end = .;

    /DISCARD/ : {
        *(.mdebug)
        *(.pdr)
        *(.comment)
        *(.gnu.attributes)
        *(.MIPS.abiflags)
    }
}