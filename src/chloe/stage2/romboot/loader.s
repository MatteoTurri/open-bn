/*
 * loader: decompresses kpatch and jumps to it. leave_kernel() of romboot
 * returns here from the exception.
 *
 * The compressed data mixes three streams, read as they are needed: bytes,
 * bits (eight in a byte, from the lowest) and nibbles (two in a byte, the low
 * one first). A 1 bit is a literal byte. Otherwise the code, this 0 included, is:
 *
 *	00	a run of 0x00 bytes if the next bit is 0, of 0xff ones if it is 1
 *	0100	a run of the byte that follows
 *	0101	a string of literal bytes
 *	0110	a copy of what was written before: the distance, then the length
 *	0111	the end
 *
 * A length or a distance is a nibble after a 0 bit, a byte after 10, two
 * bytes after 11.
 */

	.set	noat
	.set	noreorder

#define KPATCH_ADDR     0x000c0000	/* where kpatch goes, and its entry */
#define STACK_TOP       0x000f0000
#define SYS_FLUSH_CACHE 100
#define INVALIDATE_ICACHE 2

	.text

	.globl	_start
	.ent	_start
_start:
	nop
	nop
	lui	$29, STACK_TOP >> 16
	lui	$4, %hi(program_lz)
	addiu	$4, $4, %lo(program_lz)
	jal	decompress
	lui	$5, KPATCH_ADDR >> 16
	move	$4, $0			/* FlushCache(0): write the data cache back */
	li	$3, SYS_FLUSH_CACHE
	syscall
	li	$4, INVALIDATE_ICACHE
	li	$3, SYS_FLUSH_CACHE
	syscall
	j	KPATCH_ADDR
	nop
	.end	_start

/*
 * u_char *decompress(const u_char *src, u_char *dst): returns the end of what it wrote.
 *
 * $4: src, $5: dst, $6: the bits left of the current byte, $7: their count, in steps of $24 so that it wraps to 0
 * after eight, $15: the nibble left, $13: get_number, called with $14 as return address, $25: the return address.
 */
	.globl	decompress
	.ent	decompress
decompress:
	move	$25, $31
	lui	$24, 0x2000
	lui	$13, %hi(get_number)
	addiu	$13, $13, %lo(get_number)
	move	$7, $0
	lbu	$6, 0($4)
	lbu	$15, 1($4)
	addiu	$4, $4, 2

next:
	jal	get_bit
	nop
	bnez	$2, literal
	nop
	jal	get_bit
	nop
	beqz	$2, run_bit
	nop
	jal	get_bit
	nop
	beqz	$2, run_or_string
	nop
	jal	get_bit
	nop
	beqz	$2, copy
	nop
	move	$31, $25		/* the end */
	jr	$31
	move	$2, $5

literal:
	lbu	$8, 0($4)
	addiu	$4, $4, 1
	sb	$8, 0($5)
	b	next
	addiu	$5, $5, 1

run_or_string:
	jal	get_bit
	nop
	bnez	$2, string
	nop
	lbu	$8, 0($4)
	b	run
	addiu	$4, $4, 1

run_bit:				/* the byte is the bit repeated */
	jal	get_bit
	nop
	neg	$8, $2
run:
	jalr	$14, $13
	nop
1:
	sb	$8, 0($5)
	addiu	$2, $2, -1
	addiu	$5, $5, 1
	nop				/* a loop this short needs them on the EE */
	nop
	bnez	$2, 1b
	nop
	b	next
	nop

string:
	jalr	$14, $13
	nop
1:
	lbu	$8, 0($4)
	addiu	$4, $4, 1
	sb	$8, 0($5)
	addiu	$2, $2, -1
	addiu	$5, $5, 1
	bnez	$2, 1b
	nop
	b	next
	nop

copy:
	jalr	$14, $13
	nop
	subu	$8, $5, $2
	jalr	$14, $13
	nop
1:
	lbu	$9, 0($8)
	addiu	$8, $8, 1
	sb	$9, 0($5)
	addiu	$2, $2, -1
	addiu	$5, $5, 1
	bnez	$2, 1b
	nop
	b	next
	nop

/* the next bit, in $2 */
get_bit:
	addu	$7, $7, $24
	beqz	$7, 1f
	andi	$2, $6, 0x1
	jr	$31
	srl	$6, $6, 1
1:					/* the last of the byte: load the next one */
	lbu	$6, 0($4)
	jr	$31
	addiu	$4, $4, 1

/* the next number, in $2; returns to $14 */
get_number:
	jal	get_bit
	nop
	beqz	$2, 2f
	nop
	jal	get_bit
	nop
	beqz	$2, 1f
	lbu	$2, 0($4)
	lbu	$3, 1($4)		/* two bytes, the low one first */
	addiu	$4, $4, 2
	sll	$3, $3, 8
	jr	$14
	or	$2, $2, $3
1:					/* a byte */
	jr	$14
	addiu	$4, $4, 1
2:					/* a nibble; none left when $15 is 0 */
	bnez	$15, 3f
	andi	$2, $15, 0xf
	lbu	$15, 0($4)
	addiu	$4, $4, 1
	andi	$2, $15, 0xf
3:
	jr	$14
	srl	$15, $15, 4
	.end	decompress
