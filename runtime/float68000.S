| SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
| Addition, subtraction, multiplication and division of float for the 68000, called
| by compiled code. IEEE 754, rounding to nearest, with infinity, NaN and denormals.
| C calling convention: arguments on the stack, result in %d0,
| %d0/%d1/%a0/%a1 may be changed.
	.text

| While calculating, bit 30 of %d0 is the first bit of the mantissa, and bit 0 is
| set if anything was lost. %d4 is the exponent, bit 31 of %d6 the sign.

	.globl	__subsf3
	.type	__subsf3,@function
__subsf3:
	movem.l	4(%sp),%d0-%d1
	bchg	#31,%d1
	bra.s	add32

	.globl	__addsf3
	.type	__addsf3,@function
__addsf3:
	movem.l	4(%sp),%d0-%d1
add32:
	movem.l	%d2-%d6,-(%sp)
	move.l	%d0,%d6
	move.l	%d0,%d5
	eor.l	%d1,%d5			| bit 31: the signs are different
	add.l	%d0,%d0
	add.l	%d1,%d1
	cmp.l	%d1,%d0
	bcc.s	1f
	exg	%d0,%d1
	eor.l	%d5,%d6
1:	cmp.l	#0xff000000,%d0
	bcc	add32_special
	move.l	%d0,%d4
	clr.w	%d4
	swap	%d4
	lsr.w	#8,%d4
	move.l	%d1,%d3
	clr.w	%d3
	swap	%d3
	lsr.w	#8,%d3
	move.l	#0xffffff,%d2
	and.l	%d2,%d0
	and.l	%d2,%d1
	addq.l	#1,%d2
	tst.w	%d4
	beq.s	2f
	or.l	%d2,%d0
	tst.w	%d3
	beq.s	3f
	or.l	%d2,%d1
	bra.s	4f
2:	moveq	#1,%d4
3:	moveq	#1,%d3
4:	lsl.l	#6,%d0
	lsl.l	#6,%d1
	sub.w	%d4,%d3
	neg.w	%d3
	beq.s	6f
	bsr	shift32
6:	tst.l	%d5
	bmi.s	7f
	add.l	%d1,%d0
	bpl	round32
	lsr.l	#1,%d0
	bcc.s	1f
	bset	#0,%d0
1:	addq.w	#1,%d4
	bra	round32

7:	sub.l	%d1,%d0
	beq	return32		| x - x is +0
	moveq	#30,%d5
	btst	%d5,%d0
	bne	round32
1:	cmp.l	#0x400000,%d0		| many bits are gone: 8 at once
	bcc.s	2f
	cmp.w	#8,%d4
	bls.s	2f
	lsl.l	#8,%d0
	subq.w	#8,%d4
	bra.s	1b
2:	btst	%d5,%d0
	bne	round32
3:	subq.w	#1,%d4
	beq.s	4f
	add.l	%d0,%d0
	btst	%d5,%d0
	beq.s	3b
	bra	round32
4:	moveq	#1,%d4
	bra	round32

add32_special:
	bne	nan32
	cmp.l	%d0,%d1
	bne	inf32
	tst.l	%d5
	bmi	nan32
	bra	inf32

| Shift %d1 right by %d3. Changes %d2 and %d3.
shift32:
	cmp.w	#32,%d3
	bcc.s	2f
	move.l	%d1,%d2
	lsr.l	%d3,%d1
	neg.w	%d3
	add.w	#32,%d3
	lsl.l	%d3,%d2
	beq.s	1f
	bset	#0,%d1
1:	rts
2:	tst.l	%d1
	beq.s	1b
	moveq	#1,%d1
	rts

round32:
	moveq	#127,%d2
	and.b	%d0,%d2
	moveq	#64,%d1
	add.l	%d1,%d0
	cmp.b	%d1,%d2
	bne.s	1f
	bclr	#7,%d0			| exactly between two numbers: to the even one
1:	lsr.l	#7,%d0
	subq.w	#1,%d4			| the first bit adds 1 to the exponent
	swap	%d4
	lsl.l	#7,%d4
	add.l	%d4,%d0
	cmp.l	#0x7f800000,%d0
	bcc.s	inf32
sign32:	tst.l	%d6
	bpl.s	return32
	bset	#31,%d0
return32:
	movem.l	(%sp)+,%d2-%d6
	rts
inf32:	move.l	#0x7f800000,%d0
	bra.s	sign32
nan32:	move.l	#0x7fc00000,%d0
	bra.s	return32
zero32:	moveq	#0,%d0
	bra.s	sign32

| %d0 is the rest, less than the divisor %d1, which has its bit 31 set. The low word of
| %d2 is the high word of the divisor.
	.macro	DIGIT32 to
	move.l	%d0,%d3
	swap	%d3
	cmp.w	%d2,%d3
	bcc.s	8f
	divu.w	%d2,%d0
	move.w	%d0,\to
	clr.w	%d0
	move.w	%d1,%d3
	mulu.w	\to,%d3
	sub.l	%d3,%d0
	bcc.s	9f
6:	subq.w	#1,\to			| the digit was too large, by 2 at most
	add.l	%d1,%d0
	bcc.s	6b
	bra.s	9f
	| DIVU would overflow: the digit is 0xffff or a little less
8:	moveq	#-1,\to
	move.w	%d1,%d3
	mulu.w	\to,%d3
	add.w	%d2,%d0
	bcs.s	7f
	swap	%d0
	clr.w	%d0
	sub.l	%d3,%d0
	bcc.s	9f
	bra.s	6b
7:	swap	%d0
	clr.w	%d0
	sub.l	%d3,%d0
9:
	.endm

	.globl	__divsf3
	.type	__divsf3,@function
__divsf3:
	movem.l	4(%sp),%d0-%d1
	movem.l	%d2-%d6,-(%sp)
	move.l	%d0,%d6
	eor.l	%d1,%d6			| sign
	add.l	%d0,%d0
	add.l	%d1,%d1
	move.l	%d0,%d4
	clr.w	%d4
	swap	%d4
	lsr.w	#8,%d4
	move.l	%d1,%d5
	clr.w	%d5
	swap	%d5
	lsr.w	#8,%d5
	move.l	#0xffffff,%d2
	and.l	%d2,%d0
	and.l	%d2,%d1
	addq.l	#1,%d2
	cmp.w	#255,%d4
	beq	div32_special
	cmp.w	#255,%d5
	beq	div32_special
	tst.w	%d4
	beq	div32_small1
	or.l	%d2,%d0
div32_second:
	tst.w	%d5
	beq	div32_small2
	or.l	%d2,%d1
div32_go:
	sub.w	%d5,%d4
	add.w	#127,%d4
	cmp.l	%d1,%d0			| the quotient of the mantissas gets 1 to 2
	bcc.s	3f
	add.l	%d0,%d0
	subq.w	#1,%d4
3:	lsl.l	#7,%d1			| the first bit is bit 31 now
	lsl.l	#6,%d0			| dividend / 2, so it is less
	move.l	%d1,%d2
	swap	%d2
	DIGIT32	%d5
	move.w	%d5,%a0
	DIGIT32	%d5
	move.w	%a0,%d1
	swap	%d1
	move.w	%d5,%d1
	tst.l	%d0
	beq.s	4f
	bset	#0,%d1
4:
end32:	| %d1 is the mantissa, first bit is bit 31: a denormal, too large, or round it
	cmp.w	#255,%d4
	bge	inf32
	moveq	#1,%d3
	tst.w	%d4
	bgt.s	5f
	sub.w	%d4,%d3			| a denormal
	addq.w	#1,%d3
	moveq	#1,%d4
5:	ext.l	%d4
	bsr	shift32
	move.l	%d1,%d0
	bra	round32

	| Move the first bit of a denormal to its place, bit 24.
div32_small1:
	tst.l	%d0
	beq.s	3f
	moveq	#1,%d4
2:	subq.w	#1,%d4
	add.l	%d0,%d0
	btst	#24,%d0
	beq.s	2b
	bra	div32_second
3:	tst.l	%d1			| 0 / x
	bne	zero32
	tst.w	%d5
	bne	zero32
	bra	nan32
div32_small2:
	tst.l	%d1
	beq	inf32			| x / 0
	moveq	#1,%d5
2:	subq.w	#1,%d5
	add.l	%d1,%d1
	btst	#24,%d1
	beq.s	2b
	bra	div32_go

div32_special:
	cmp.w	#255,%d4
	bne.s	1f
	tst.l	%d0
	bne	nan32
	cmp.w	#255,%d5
	beq	nan32
	bra	inf32
1:	tst.l	%d1
	bne	nan32
	bra	zero32

	.globl	__mulsf3
	.type	__mulsf3,@function
__mulsf3:
	movem.l	4(%sp),%d0-%d1
	movem.l	%d2-%d6,-(%sp)
	move.l	%d0,%d6
	eor.l	%d1,%d6			| sign
	add.l	%d0,%d0
	add.l	%d1,%d1
	move.l	%d0,%d4
	clr.w	%d4
	swap	%d4
	lsr.w	#8,%d4
	move.l	%d1,%d5
	clr.w	%d5
	swap	%d5
	lsr.w	#8,%d5
	move.l	#0xffffff,%d2
	and.l	%d2,%d0
	and.l	%d2,%d1
	addq.l	#1,%d2
	cmp.w	#255,%d4
	beq	mul32_special
	cmp.w	#255,%d5
	beq	mul32_special
	tst.w	%d4
	beq	mul32_small1
	or.l	%d2,%d0
mul32_second:
	tst.w	%d5
	beq	mul32_small2
	or.l	%d2,%d1
mul32_go:
	add.w	%d5,%d4
	sub.w	#127,%d4
	lsl.l	#6,%d0			| the first bit is bit 30, so the sums fit
	lsl.l	#6,%d1
	move.w	%d0,%d2
	move.w	%d1,%d3
	swap	%d0
	swap	%d1
	move.w	%d3,%d5
	mulu.w	%d2,%d5			| al * bl
	mulu.w	%d1,%d2			| al * bh
	mulu.w	%d0,%d3			| ah * bl
	mulu.w	%d0,%d1			| ah * bh
	add.l	%d3,%d2
	move.w	%d5,%d3
	clr.w	%d5
	swap	%d5
	add.l	%d5,%d2
	or.w	%d2,%d3			| the bits below the result
	clr.w	%d2
	swap	%d2
	add.l	%d2,%d1
	tst.w	%d3
	beq.s	1f
	bset	#0,%d1
1:	lsl.l	#2,%d1			| the first bit is bit 30 or 31 now
	bmi.s	2f
	add.l	%d1,%d1
	bra	end32
2:	addq.w	#1,%d4
	bra	end32

	| Move the first bit of a denormal to its place, bit 24.
mul32_small1:
	tst.l	%d0
	beq	zero32
	moveq	#1,%d4
1:	subq.w	#1,%d4
	add.l	%d0,%d0
	btst	#24,%d0
	beq.s	1b
	bra	mul32_second
mul32_small2:
	tst.l	%d1
	beq	zero32
	moveq	#1,%d5
1:	subq.w	#1,%d5
	add.l	%d1,%d1
	btst	#24,%d1
	beq.s	1b
	bra	mul32_go

mul32_special:
	cmp.w	#255,%d4
	beq.s	1f
	exg	%d0,%d1
	exg	%d4,%d5
1:	tst.l	%d0
	bne	nan32
	cmp.w	#255,%d5
	beq.s	2f
	or.w	%d5,%d1
	tst.l	%d1
	beq	nan32			| infinity * 0
	bra	inf32
2:	tst.l	%d1
	bne	nan32
	bra	inf32
