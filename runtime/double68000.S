| SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
| Addition, subtraction, multiplication and division of double for the 68000, called
| by compiled code. IEEE 754, rounding to nearest, with infinity, NaN and denormals.
| C calling convention: arguments on the stack, result in %d0:%d1,
| %d0/%d1/%a0/%a1 may be changed.
	.text

| While calculating, a number is %d0:%d1:%d6: bit 20 of %d0 is the first bit of the
| mantissa, %d6 has the bits below the last one, and its bit 0 is set if anything
| was lost. %d4 is the exponent as in the format, 1 for denormals too. Bit 31 of
| %a0 is the sign.

	.globl	__subdf3
	.type	__subdf3,@function
__subdf3:
	movem.l	%d2-%d7,-(%sp)
	movem.l	28(%sp),%d0-%d3
	bchg	#31,%d2
	bra.s	add64

	.globl	__adddf3
	.type	__adddf3,@function
__adddf3:
	movem.l	%d2-%d7,-(%sp)
	movem.l	28(%sp),%d0-%d3
add64:
	move.l	%d0,%d7			| sign of the result
	move.l	%d0,%d4
	eor.l	%d2,%d4
	move.l	%d4,%a1			| bit 31: the signs are different
	add.l	%d0,%d0
	add.l	%d2,%d2
	cmp.l	%d2,%d0			| the larger one to %d0:%d1
	bhi.s	2f
	bne.s	1f
	cmp.l	%d3,%d1
	bcc.s	2f
1:	exg	%d0,%d2
	exg	%d1,%d3
	eor.l	%d4,%d7
2:	move.l	%d7,%a0
	cmp.l	#0xffe00000,%d0
	bcc	add64_special
	move.l	%d0,%d4
	clr.w	%d4
	swap	%d4
	lsr.w	#5,%d4
	move.l	%d2,%d5
	clr.w	%d5
	swap	%d5
	lsr.w	#5,%d5
	move.l	#0x1fffff,%d6
	and.l	%d6,%d0
	and.l	%d6,%d2
	addq.l	#1,%d6			| the first bit, not stored in the format
	tst.w	%d4
	beq.s	3f
	or.l	%d6,%d0
	tst.w	%d5
	beq.s	4f
	or.l	%d6,%d2
	bra.s	5f
3:	moveq	#1,%d4
4:	moveq	#1,%d5
5:	lsr.l	#1,%d0
	lsr.l	#1,%d2
	moveq	#0,%d6
	sub.w	%d4,%d5
	neg.w	%d5
	beq.s	6f
	cmp.w	#96,%d5
	bls.s	1f
	moveq	#96,%d5
1:	bsr	shift64
6:	move.l	%a1,%d7
	bmi.s	7f

	add.l	%d3,%d1
	addx.l	%d2,%d0
	btst	#21,%d0
	beq	round64
	lsr.l	#1,%d0
	roxr.l	#1,%d1
	roxr.l	#1,%d6
	bcc.s	1f
	bset	#0,%d6
1:	addq.w	#1,%d4
	bra	round64

7:	neg.l	%d6
	subx.l	%d3,%d1
	subx.l	%d2,%d0
	btst	#20,%d0
	bne	round64
	move.l	%d0,%d5
	or.l	%d1,%d5
	or.l	%d6,%d5
	beq	return64		| x - x is +0
	moveq	#16,%d5
	moveq	#32,%d7
1:	cmp.l	%d7,%d0			| many bits are gone: 16 at once
	bcc.s	2f
	cmp.w	%d5,%d4
	bls.s	2f
	swap	%d0
	swap	%d1
	move.w	%d1,%d0
	swap	%d6
	move.w	%d6,%d1
	clr.w	%d6
	sub.w	%d5,%d4
	bra.s	1b
2:	btst	#20,%d0
	bne	round64
3:	subq.w	#1,%d4
	beq.s	4f
	add.l	%d6,%d6
	addx.l	%d1,%d1
	addx.l	%d0,%d0
	btst	#20,%d0
	beq.s	3b
	bra	round64
4:	moveq	#1,%d4
	bra	round64

	| %d0 is the high word of the larger one without its sign, twice
add64_special:
	bne	nan64
	tst.l	%d1
	bne	nan64
	cmp.l	%d0,%d2			| infinity - infinity
	bne	inf64
	move.l	%a1,%d4
	bmi	nan64
	bra	inf64

| Shift %d2:%d3 right by %d5, at most 96, and the bits that drop out into %d6.
| Changes %d5 and %d7. shift64_more: %d6 already has bits.
shift64:
	moveq	#0,%d6
shift64_more:
1:	cmp.w	#32,%d5
	bcs.s	3f
	move.l	%d6,%d7
	move.l	%d3,%d6
	move.l	%d2,%d3
	moveq	#0,%d2
	tst.l	%d7
	beq.s	2f
	bset	#0,%d6
2:	sub.w	#32,%d5
	bra.s	1b
3:	cmp.w	#16,%d5
	bcs.s	5f
	move.w	%d6,%d7
	move.w	%d3,%d6
	swap	%d6
	move.w	%d2,%d3
	swap	%d3
	clr.w	%d2
	swap	%d2
	tst.w	%d7
	beq.s	4f
	bset	#0,%d6
4:	sub.w	#16,%d5
5:	tst.w	%d5
	beq.s	7f
	moveq	#-1,%d7
	lsr.l	%d5,%d7
	tst.l	%d6
	beq.s	6f
	ror.l	%d5,%d6
	move.l	%d6,-(%sp)
	and.l	%d7,%d6
	cmp.l	(%sp)+,%d6
	beq.s	6f
	bset	#0,%d6
6:	ror.l	%d5,%d3
	ror.l	%d5,%d2
	move.l	%d3,%d5
	and.l	%d7,%d3
	eor.l	%d3,%d5
	or.l	%d5,%d6
	move.l	%d2,%d5
	and.l	%d7,%d2
	eor.l	%d2,%d5
	or.l	%d5,%d3
7:	rts

	| Round %d0:%d1:%d6 and put it together.
round64:
	add.l	%d6,%d6
	bcc.s	2f
	bne.s	1f
	btst	#0,%d1			| exactly between two numbers: to the even one
	beq.s	2f
1:	addq.l	#1,%d1
	bcc.s	2f
	addq.l	#1,%d0
2:	subq.w	#1,%d4			| the first bit adds 1 to the exponent
	swap	%d4
	lsl.l	#4,%d4
	add.l	%d4,%d0
	cmp.l	#0x7ff00000,%d0
	bcc.s	inf64
sign64:	move.l	%a0,%d7
	bpl.s	return64
	bset	#31,%d0
return64:
	movem.l	(%sp)+,%d2-%d7
	rts
inf64:	move.l	#0x7ff00000,%d0
	moveq	#0,%d1
	bra.s	sign64
nan64:	move.l	#0x7ff80000,%d0
	moveq	#0,%d1
	bra.s	return64
zero64:	moveq	#0,%d0
	moveq	#0,%d1
	bra.s	sign64

| One step of a long division with digits of 16 bits. %d0:%d1 is the rest, less than
| the divisor %d6:%d7, which is also at (%sp) and has its bit 31 set. The digit goes to
| \to. %d5 counts what is above bit 63 of the rest.
	.macro	DIGIT64 to
	moveq	#0,%d5
	move.l	%d0,%d3
	swap	%d3
	cmp.w	(%sp),%d3
	bcc.s	8f
	divu.w	(%sp),%d0
	move.w	%d0,%d2
	swap	%d1
	move.w	%d1,%d0
	clr.w	%d1
7:	move.w	2(%sp),%d3
	mulu.w	%d2,%d3
	move.w	%d2,%d4
	mulu.w	6(%sp),%d4
	sub.l	%d4,%d1
	subx.l	%d3,%d0
	moveq	#0,%d4
	subx.w	%d4,%d5
	move.w	4(%sp),%d3
	mulu.w	%d2,%d3
	swap	%d3
	move.w	%d3,%d4
	clr.w	%d3
	sub.l	%d3,%d1
	subx.l	%d4,%d0
	moveq	#0,%d4
	subx.w	%d4,%d5
	bpl.s	9f
6:	subq.w	#1,%d2			| the digit was too large, by 2 at most
	add.l	%d7,%d1
	addx.l	%d6,%d0
	addx.w	%d4,%d5
	bmi.s	6b
	bra.s	9f
	| DIVU would overflow: the digit is 0xffff or a little less
8:	moveq	#0,%d3
	move.w	%d0,%d3
	add.w	(%sp),%d3
	moveq	#0,%d4
	addx.w	%d4,%d5
	move.w	%d3,%d0
	swap	%d0
	swap	%d1
	move.w	%d1,%d0
	clr.w	%d1
	moveq	#-1,%d2
	bra.s	7b
9:	move.w	%d2,\to
	.endm

	.globl	__divdf3
	.type	__divdf3,@function
__divdf3:
	movem.l	%d2-%d7,-(%sp)
	movem.l	28(%sp),%d0-%d3
	move.l	%d0,%d4
	eor.l	%d2,%d4
	move.l	%d4,%a0			| sign
	add.l	%d0,%d0
	add.l	%d2,%d2
	move.l	%d0,%d4
	clr.w	%d4
	swap	%d4
	lsr.w	#5,%d4
	move.l	%d2,%d5
	clr.w	%d5
	swap	%d5
	lsr.w	#5,%d5
	move.l	#0x1fffff,%d6
	and.l	%d6,%d0
	and.l	%d6,%d2
	addq.l	#1,%d6
	cmp.w	#2047,%d4
	beq	div64_special
	cmp.w	#2047,%d5
	beq	div64_special
	tst.w	%d4
	beq	div64_small1
	or.l	%d6,%d0
div64_second:
	tst.w	%d5
	beq	div64_small2
	or.l	%d6,%d2
div64_go:
	lsr.l	#1,%d0
	lsr.l	#1,%d2
	sub.w	%d5,%d4
	add.w	#1023,%d4
	cmp.l	%d2,%d0			| the quotient of the mantissas gets 1 to 2
	bhi.s	4f
	bne.s	3f
	cmp.l	%d3,%d1
	bcc.s	4f
3:	add.l	%d1,%d1
	addx.l	%d0,%d0
	subq.w	#1,%d4
4:	move.w	%d4,%a1
	moveq	#11,%d5			| divisor << 11
	lsl.l	%d5,%d2
	rol.l	%d5,%d3
	move.l	%d3,%d4
	and.l	#0x7ff,%d4
	or.l	%d4,%d2
	eor.l	%d4,%d3
	move.l	%d2,%d6
	move.l	%d3,%d7
	moveq	#10,%d5			| dividend << 10, so it is less
	lsl.l	%d5,%d0
	rol.l	%d5,%d1
	move.l	%d1,%d4
	and.l	#0x3ff,%d4
	or.l	%d4,%d0
	eor.l	%d4,%d1
	subq.l	#8,%sp
	movem.l	%d6-%d7,-(%sp)
	DIGIT64	8(%sp)
	DIGIT64	10(%sp)
	DIGIT64	12(%sp)
	DIGIT64	14(%sp)
	addq.l	#8,%sp
	move.l	(%sp)+,%d2
	move.l	(%sp)+,%d3
	or.l	%d1,%d0
	beq.s	5f
	bset	#0,%d3
5:	move.w	%a1,%d6
	ext.l	%d6
	moveq	#11,%d5
	cmp.w	#2047,%d6
	bge	inf64
	tst.w	%d6
	bgt.s	7f
	sub.w	%d6,%d5			| a denormal
	addq.w	#1,%d5
	moveq	#1,%d6
	cmp.w	#96,%d5
	bls.s	7f
	moveq	#96,%d5
7:	move.l	%d6,%d4
	bsr	shift64
	move.l	%d2,%d0
	move.l	%d3,%d1
	bra	round64

	| Move the first bit of a denormal to its place (bit 21 before the shift).
div64_small1:
	moveq	#1,%d4
	move.l	%d0,%d7
	or.l	%d1,%d7
	beq.s	4f
	lsr.l	#1,%d0
1:	subq.w	#1,%d4
	add.l	%d1,%d1
	addx.l	%d0,%d0
	btst	#20,%d0
	beq.s	1b
	add.l	%d0,%d0
	bra	div64_second
4:	or.w	%d5,%d7			| 0 / x
	or.l	%d2,%d7
	or.l	%d3,%d7
	beq	nan64
	bra	zero64
div64_small2:
	moveq	#1,%d5
	move.l	%d2,%d7
	or.l	%d3,%d7
	beq	inf64			| x / 0
	lsr.l	#1,%d2
1:	subq.w	#1,%d5
	add.l	%d3,%d3
	addx.l	%d2,%d2
	btst	#20,%d2
	beq.s	1b
	add.l	%d2,%d2
	bra	div64_go

div64_special:
	cmp.w	#2047,%d4
	bne.s	1f
	or.l	%d1,%d0
	bne	nan64
	cmp.w	#2047,%d5
	beq	nan64
	bra	inf64
1:	or.l	%d3,%d2
	bne	nan64
	bra	zero64

| One step of a multiplication: %d0:%d1 = (%d0:%d1 + %d5:%d6 * \from) >> 16. The word
| that drops out goes into %d7. The sum has 80 bits at most, bit 64 is in X for a while.
	.macro	MUL64 from, last=0
	move.w	\from,%d2
	beq.s	8f
	move.w	%d6,%d3
	mulu.w	%d2,%d3
	move.w	%d5,%d4
	mulu.w	%d2,%d4
	add.l	%d3,%d1
	addx.l	%d4,%d0
	.if	\last
	swap	%d7
	move.w	%d1,%d7
	swap	%d7
	.else
	or.w	%d1,%d7
	.endif
	move.w	%d0,%d1
	swap	%d1
	moveq	#0,%d3
	move.w	%d3,%d0
	addx.w	%d3,%d0
	swap	%d0
	swap	%d5
	swap	%d6
	move.w	%d6,%d3
	mulu.w	%d2,%d3
	move.w	%d5,%d4
	mulu.w	%d2,%d4
	add.l	%d3,%d1
	addx.l	%d4,%d0
	.if	\last==0
	swap	%d5
	swap	%d6
	bra.s	9f
	.endif
8:	.if	\last==0			| the last word is never 0
	or.w	%d1,%d7
	move.w	%d0,%d1
	swap	%d1
	clr.w	%d0
	swap	%d0
	.endif
9:
	.endm

	.globl	__muldf3
	.type	__muldf3,@function
__muldf3:
	movem.l	%d2-%d7,-(%sp)
	movem.l	28(%sp),%d0-%d3
	move.l	%d0,%d4
	eor.l	%d2,%d4
	move.l	%d4,%a0			| sign
	add.l	%d0,%d0
	add.l	%d2,%d2
	move.l	%d0,%d4
	clr.w	%d4
	swap	%d4
	lsr.w	#5,%d4
	move.l	%d2,%d5
	clr.w	%d5
	swap	%d5
	lsr.w	#5,%d5
	move.l	#0x1fffff,%d6
	and.l	%d6,%d0
	and.l	%d6,%d2
	addq.l	#1,%d6
	cmp.w	#2047,%d4
	beq	mul64_special
	cmp.w	#2047,%d5
	beq	mul64_special
	tst.w	%d4
	beq	mul64_small1
	or.l	%d6,%d0
mul64_second:
	tst.w	%d5
	beq	mul64_small2
	or.l	%d6,%d2
mul64_go:
	add.w	%d5,%d4
	sub.w	#1023,%d4
	move.w	%d4,%a1
	lsr.l	#1,%d0
	lsr.l	#1,%d2
	movem.l	%d2-%d3,-(%sp)
	moveq	#11,%d5			| %d5:%d6 = first number << 11
	lsl.l	%d5,%d0
	rol.l	%d5,%d1
	move.l	%d1,%d6
	and.l	#0x7ff,%d1
	eor.l	%d1,%d6
	or.l	%d1,%d0
	move.l	%d0,%d5
	moveq	#0,%d0
	moveq	#0,%d1
	moveq	#0,%d7
	MUL64	6(%sp)
	MUL64	4(%sp)
	MUL64	2(%sp)
	MUL64	(%sp),1
	addq.l	#8,%sp
	move.l	%d7,%d6
	moveq	#0,%d4
	move.w	%a1,%d4
	btst	#20,%d0			| the first bit is bit 19 or 20
	bne.s	1f
	add.l	%d6,%d6
	addx.l	%d1,%d1
	addx.l	%d0,%d0
	bra.s	2f
1:	addq.w	#1,%d4
2:	cmp.w	#2047,%d4
	bge	inf64
	tst.w	%d4
	bgt	round64
	moveq	#1,%d5			| a denormal
	sub.w	%d4,%d5
	cmp.w	#96,%d5
	bls.s	3f
	moveq	#96,%d5
3:	move.l	%d0,%d2
	move.l	%d1,%d3
	bsr	shift64_more
	move.l	%d2,%d0
	move.l	%d3,%d1
	moveq	#1,%d4
	bra	round64

	| Move the first bit of a denormal to its place (bit 21 before the shift).
mul64_small1:
	moveq	#1,%d4
	move.l	%d0,%d7
	or.l	%d1,%d7
	beq	zero64
	lsr.l	#1,%d0
1:	subq.w	#1,%d4
	add.l	%d1,%d1
	addx.l	%d0,%d0
	btst	#20,%d0
	beq.s	1b
	add.l	%d0,%d0
	bra	mul64_second
mul64_small2:
	moveq	#1,%d5
	move.l	%d2,%d7
	or.l	%d3,%d7
	beq	zero64
	lsr.l	#1,%d2
1:	subq.w	#1,%d5
	add.l	%d3,%d3
	addx.l	%d2,%d2
	btst	#20,%d2
	beq.s	1b
	add.l	%d2,%d2
	bra	mul64_go

mul64_special:
	cmp.w	#2047,%d4
	beq.s	1f
	exg	%d0,%d2
	exg	%d1,%d3
	exg	%d4,%d5
1:	or.l	%d1,%d0
	bne	nan64
	or.l	%d3,%d2
	cmp.w	#2047,%d5
	beq.s	2f
	or.w	%d5,%d2
	tst.l	%d2
	beq	nan64			| infinity * 0
	bra	inf64
2:	tst.l	%d2
	bne	nan64
	bra	inf64
