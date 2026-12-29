| 32-bit multiply and divide for the 68000, called by compiled code.
| C calling convention: arguments on the stack, result in %d0,
| %d0/%d1/%a0/%a1 may be changed.
	.text

	.globl	__mulsi3
	.type	__mulsi3,@function
__mulsi3:
	move.w	4(%sp),%d0
	mulu.w	10(%sp),%d0		| ah * bl
	move.w	6(%sp),%d1
	mulu.w	8(%sp),%d1		| al * bh
	add.w	%d1,%d0
	swap	%d0
	clr.w	%d0
	move.w	6(%sp),%d1
	mulu.w	10(%sp),%d1		| al * bl
	add.l	%d1,%d0
	rts

| %d0 / %d1 -> quotient %d0, remainder %d1
udivmod:
	move.l	%d2,%a0
	move.l	%d3,%a1
	cmp.l	#0x10000,%d1
	bcc.s	2f
	| The divisor fits in 16 bits: two hardware divisions
	move.l	%d0,%d2
	clr.w	%d2
	swap	%d2
	beq.s	1f
	divu.w	%d1,%d2			| remainder:quotient of the high word
1:	move.w	%d2,%d3
	move.w	%d0,%d2
	divu.w	%d1,%d2			| remainder:quotient of the low word
	swap	%d3
	move.w	%d2,%d3
	move.l	%d3,%d0
	clr.w	%d2
	swap	%d2
	bra.s	5f
	| The quotient fits in 16 bits: 16 steps of shift and subtract
2:	move.l	%d0,%d2
	clr.w	%d2
	swap	%d2
	swap	%d0
	clr.w	%d0
	moveq	#15,%d3
3:	add.l	%d0,%d0
	addx.l	%d2,%d2
	cmp.l	%d1,%d2
	bcs.s	4f
	sub.l	%d1,%d2
	addq.w	#1,%d0
4:	dbra	%d3,3b
5:	move.l	%d2,%d1
	move.l	%a0,%d2
	move.l	%a1,%d3
	rts

	.globl	__udivsi3
	.type	__udivsi3,@function
__udivsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
	bra.s	udivmod

	.globl	__umodsi3
	.type	__umodsi3,@function
__umodsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
	bsr.s	udivmod
	move.l	%d1,%d0
	rts

| |%d0| / |%d1| of the arguments of the caller
sdivmod:
	move.l	12(%sp),%d1
	bpl.s	1f
	neg.l	%d1
1:	move.l	8(%sp),%d0
	bpl.s	2f
	neg.l	%d0
2:	bra.s	udivmod

	.globl	__divsi3
	.type	__divsi3,@function
__divsi3:
	bsr.s	sdivmod
	tst.b	4(%sp)
	bpl.s	1f
	neg.l	%d0
1:	tst.b	8(%sp)
	bpl.s	2f
	neg.l	%d0
2:	rts

	.globl	__modsi3
	.type	__modsi3,@function
__modsi3:
	bsr.s	sdivmod
	move.l	%d1,%d0
	tst.b	4(%sp)
	bpl.s	1f
	neg.l	%d0
1:	rts

	.section .note.GNU-stack,"",@progbits
