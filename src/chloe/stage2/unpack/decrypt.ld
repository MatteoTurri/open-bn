/* decrypt: the entry of stage 2. unpack, which it decrypts, follows at 0xc00. */
ENTRY(_start)
SECTIONS
{
	.text 0xa1000000 : {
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
