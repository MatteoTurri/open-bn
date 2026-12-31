/*
 * libkernl: the system calls that EELOAD uses. A negative number is for the
 * interrupt handlers.
 */

	.set	noat
	.set	noreorder

	.macro	SYSCALL_STUB name, number
	.globl	\name
	.ent	\name
\name:
	addiu	$3, $0, \number
	syscall
	jr	$31
	nop
	.end	\name
	.endm

	.text
	.align	4
	SYSCALL_STUB	Exit, 4
	SYSCALL_STUB	ExecPS2, 7
	SYSCALL_STUB	FlushCache, 100
	SYSCALL_STUB	sceSifSetDChain, 120
	SYSCALL_STUB	ExecOSD, 123
	SYSCALL_STUB	AddDmacHandler, 18
	SYSCALL_STUB	RemoveDmacHandler, 19
	SYSCALL_STUB	_iWakeupThread, -52
	SYSCALL_STUB	CreateSema, 64
	SYSCALL_STUB	DeleteSema, 65
	SYSCALL_STUB	iSignalSema, -67
	SYSCALL_STUB	WaitSema, 68
	SYSCALL_STUB	sceSifStopDma, 107
	SYSCALL_STUB	sceSifSetDma, 119
	SYSCALL_STUB	isceSifSetDma, -119
	SYSCALL_STUB	isceSifSetDChain, -120
	SYSCALL_STUB	sceSifSetReg, 121
	SYSCALL_STUB	sceSifGetReg, 122
	SYSCALL_STUB	_EnableDmac, 22
	SYSCALL_STUB	_DisableDmac, 23
