/* unpack: decrypt starts it. romboot, which it makes from the packets, takes their place. */
ENTRY(unscramble_romboot)
SECTIONS
{
	.text 0xa1000c00 : {
		*(.text)
		QUAD(0)
	}
	.reginfo : { *(.reginfo) }
	.data ALIGN(128) : { *(.data) }
	.ctors : { *(.ctors) }
	.dtors : { *(.dtors) }
	.eh_frame : { *(.eh_frame) }
	.rodata ALIGN(128) : { *(.rodata) }
	.packets 0xa1002000 : { *(.packets) }
}
