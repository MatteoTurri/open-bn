/* The start of the lists of constructors and destructors; crtend.s has the end. The first object of a program. */

	.section .ctors,"aw"
	.word	-1

	.section .dtors,"aw"
	.word	-1
