/*
 * The code libkernl copies into the kernel, linked at the address it copies it to, which is given on the
 * command line. The .text and the .data are copied, the .bss follows them there.
 */
SECTIONS
{
	.text : { *(.text) QUAD(0) }
	.data ALIGN(128) : { *(.data) }
	.bss : { *(.bss) *(COMMON) }
	/DISCARD/ : { *(*) }
}
