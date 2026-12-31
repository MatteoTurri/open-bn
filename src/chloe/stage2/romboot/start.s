/* The entry of romboot. */

	.set	noat
	.set	noreorder

	.text

	.globl	_start
	.ent	_start
_start:
	nop
	nop
	nop
	nop
	lui	$4, 0			/* arguments of its own, as in decrypt: zero, and not used */
	ori	$4, $4, 0
	lui	$5, 0
	ori	$5, $5, 0
	lui	$6, 0
	ori	$6, $6, 0
	lui	$7, 0
	ori	$7, $7, 0
	lui	$8, 0
	ori	$8, $8, 0
	lui	$9, 0
	ori	$9, $9, 0
start_with_args:			/* unpack enters here, with the arguments of decrypt */
	lui	$29, %hi(_stack_top)
	addiu	$29, $29, %lo(_stack_top)
	j	boot_rom_kernel
	nop
	.end	_start
