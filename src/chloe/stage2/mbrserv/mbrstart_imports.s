/* The IOP library functions mbrstart.c calls. */

	.include "imports.inc"

	.set	noreorder
	.set	noat
	.text

	IMPORT_START	modload, 0x0105
	IMPORT		StartModule, 8
	IMPORT		LoadModuleBuffer, 10
	IMPORT_END
