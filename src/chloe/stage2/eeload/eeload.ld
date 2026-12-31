/*
 * EELOAD, at 0x82000 in the memory of the kernel. The SIF part of libkernl has a section for each function:
 * those sections are not named here and go after .text.
 */
ENTRY(_start)
SECTIONS
{
	.text 0x82000 : { *(.text) }
	.fini : { QUAD(0) }
	.data ALIGN(128) : { *(.data) }
	.rodata ALIGN(128) : { *(.rodata) }
	_gp = ALIGN(128) + 0x7ff0;
	.bss ALIGN(128) : {
		_fbss = .;
		*(.bss)
		*(COMMON)
	}
	_end = .;
}
