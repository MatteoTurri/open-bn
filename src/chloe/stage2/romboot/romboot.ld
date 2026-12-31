/* romboot: unpack enters it at start_with_args. The loader is in its .rodata. */
ENTRY(_start)
SECTIONS
{
	.text 0xa1002000 : {
		*(.text)
		QUAD(0)
	}
	/* the .reginfo of a program of the SDK: no registers used, and _gp */
	.registers : {
		QUAD(0)
		QUAD(0)
		LONG(0)
		LONG(_gp)
	}
	.data ALIGN(128) : { *(.data) }
	.ctors : { *(.ctors) }
	.dtors : { *(.dtors) }
	.eh_frame : { *(.eh_frame) }
	.rodata ALIGN(128) : { *(.rodata) }
	_gp = ALIGN(128) + 0x7ff0;
	.bss ALIGN(128) : {
		*(.bss)
		*(COMMON)
	}
	. = ALIGN(128);
	_stack_top = . + 0x10000;
}
