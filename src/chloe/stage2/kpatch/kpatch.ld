/* kpatch: an EE program at 0xc0000, laid out as the SDK's application script does. */
ENTRY(_start)
_heap_size = -1;
_stack_size = 0x10000;
SECTIONS
{
	.text 0x000c0000 : {
		*(.text)
		QUAD(0)
	}
	/* the use of the registers (.reginfo): none declared, and _gp */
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
		_fbss = .;
		*(.bss)
		*(COMMON)
	}
	_stack = .;
	_end = . + _stack_size;
}
