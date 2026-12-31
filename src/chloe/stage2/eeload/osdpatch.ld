/* osdpatch.c: the routine EELOAD copies into OSDSYS; its argument vector follows it, on a cache line pair. */
ENTRY(osd_loadexec)
SECTIONS
{
	.text 0x4f0000 : { *(.text) }
	.bss ALIGN(128) : { *(.bss) }
	/DISCARD/ : { *(*) }
}
