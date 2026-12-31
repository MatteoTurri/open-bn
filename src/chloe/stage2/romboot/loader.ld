/* loader: romboot copies it to 0x200000 and the kernel returns to it. Its data is the compressed kpatch. */
ENTRY(_start)
SECTIONS
{
	.text 0x200000 : {
		*(.text)
		QUAD(0)
	}
	.reginfo : { *(.reginfo) }
	.data ALIGN(128) : { *(.data) }
	.ctors : { *(.ctors) }
	.dtors : { *(.dtors) }
	.eh_frame : { *(.eh_frame) }
	.rodata ALIGN(128) : { *(.rodata) }
}
