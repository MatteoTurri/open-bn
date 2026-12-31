/*
 * EELOAD's startup code: clears .bss, makes the main thread with its stack
 * and the heap and calls main() with the arguments the kernel left in _args.
 */

	.set	noat
	.set	noreorder

/* system calls */
	.equ	SYS_EXIT_THREAD, 35
	.equ	SYS_SETUP_THREAD, 60
	.equ	SYS_SETUP_HEAP, 61

/* argc, argv[16] and the strings they point to */
	.equ	ARG_SIZE, 4 + 16 * 4 + 256

	.equ	STACK_SIZE, 0x2000
	.equ	HEAP_SIZE, 0x2000

	.text
	.globl	_start
	.ent	_start
_start:
	nop
	nop

/* clear .bss, a quadword at a time */
	lui	$2, %hi(_fbss)
	lui	$3, %hi(_end)
	addiu	$2, $2, %lo(_fbss)
	addiu	$3, $3, %lo(_end)
1:
	nop
	nop
	sq	$0, 0($2)
	sltu	$1, $2, $3
	nop
	bne	$1, $0, 1b
	addiu	$2, $2, 16

/* SetupThread(_gp, _stack, STACK_SIZE, _args, _root): returns the stack pointer */
	lui	$4, %hi(_gp)
	lui	$5, %hi(_stack)
	lui	$6, %hi(STACK_SIZE)
	lui	$7, %hi(_args)
	lui	$8, %hi(_root)
	addiu	$4, $4, %lo(_gp)
	addiu	$5, $5, %lo(_stack)
	addiu	$6, $6, %lo(STACK_SIZE)
	addiu	$7, $7, %lo(_args)
	addiu	$8, $8, %lo(_root)
	move	$28, $4
	addiu	$3, $0, SYS_SETUP_THREAD
	syscall
	move	$29, $2

/* SetupHeap(_end, HEAP_SIZE) */
	lui	$4, %hi(_end)
	lui	$5, %hi(HEAP_SIZE)
	addiu	$4, $4, %lo(_end)
	addiu	$5, $5, %lo(HEAP_SIZE)
	addiu	$3, $0, SYS_SETUP_HEAP
	syscall

	jal	FlushCache
	move	$4, $0

/* main(argc, argv), then Exit() with what it returns */
	ei
	lui	$2, %hi(_args)
	addiu	$2, $2, %lo(_args)
	lw	$4, 0($2)
	jal	main
	addiu	$5, $2, 4

	j	Exit
	move	$4, $2
	.end	_start

	.align	3
	.globl	_exit
	.ent	_exit
_exit:
	j	Exit
	move	$4, $0
	.end	_exit

/* where the main thread goes when it returns */
	.align	3
	.ent	_root
_root:
	addiu	$3, $0, SYS_EXIT_THREAD
	syscall
	.end	_root

	.bss
	.align	6
_stack:
	.space	STACK_SIZE
_args:
	.space	ARG_SIZE
