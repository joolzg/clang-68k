| SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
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

| Unsigned division. DIVU.W gives 16 bits, and is enough if the high word of the dividend is less
| than the divisor. The names with "loaded" are for the signed functions: arguments in %d0 and %d1.

	.globl	__udivsi3
	.type	__udivsi3,@function
__udivsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
udiv_loaded:
	swap	%d1
	tst.w	%d1
	bne.s	2f
	swap	%d1
	swap	%d0
	cmp.w	%d1,%d0
	bcc.s	1f
	swap	%d0
	divu.w	%d1,%d0
	moveq	#0,%d1
	move.w	%d0,%d1
	move.l	%d1,%d0
	rts
1:	swap	%d0			| two divisions; the first one traps if the divisor is 0
	move.w	%d0,%a0
	clr.w	%d0
	swap	%d0
	divu.w	%d1,%d0
	move.w	%d0,%a1
	move.w	%a0,%d0			| remainder:low word
	divu.w	%d1,%d0
	move.w	%a1,%d1
	swap	%d1
	move.w	%d0,%d1
	move.l	%d1,%d0
	rts
2:	bsr.s	large
	move.l	%d1,%d0
	rts

	.globl	__umodsi3
	.type	__umodsi3,@function
__umodsi3:
	move.l	4(%sp),%d0
	move.l	8(%sp),%d1
umod_loaded:
	swap	%d1
	tst.w	%d1
	bne.s	large
	swap	%d1
	swap	%d0
	cmp.w	%d1,%d0
	bcc.s	1f
	swap	%d0
	divu.w	%d1,%d0
	clr.w	%d0
	swap	%d0
	rts
1:	swap	%d0
	move.w	%d0,%a0
	clr.w	%d0
	swap	%d0
	divu.w	%d1,%d0
	move.w	%a0,%d0
	divu.w	%d1,%d0
	clr.w	%d0
	swap	%d0
	rts

| The divisor has more than 16 bits, the quotient at most 16. %d0: dividend, %d1: divisor with
| exchanged words. Returns the remainder in %d0 and the quotient in %d1.
| Shift both until the divisor has 16 bits. The quotient of that is right or too large by 1.
large:	move.l	%d2,%a0
	move.l	%d3,%a1
	move.w	%d1,%d3			| high word, not 0
	swap	%d1
	moveq	#0,%d2
	cmp.w	#0x100,%d3
	bcs.s	1f
	moveq	#8,%d2
	lsr.w	#8,%d3
1:	addq.w	#1,%d2
	lsr.w	#1,%d3
	bne.s	1b
	move.l	%d1,-(%sp)
	move.l	%d0,%d3
	lsr.l	%d2,%d3
	lsr.l	%d2,%d1
	divu.w	%d1,%d3
	move.l	(%sp)+,%d1
	| Subtract quotient * divisor. If that is less than 0, the quotient was too large.
	move.l	%d1,%d2
	swap	%d2
	mulu.w	%d3,%d2
	swap	%d2
	tst.w	%d2
	bne.s	3f
	sub.l	%d2,%d0
	bcs.s	4f
	move.w	%d1,%d2
	mulu.w	%d3,%d2
	sub.l	%d2,%d0
	bcs.s	5f
2:	moveq	#0,%d1
	move.w	%d3,%d1
	move.l	%a0,%d2
	move.l	%a1,%d3
	rts
3:	clr.w	%d2
	sub.l	%d2,%d0
4:	move.w	%d1,%d2
	mulu.w	%d3,%d2
	sub.l	%d2,%d0
5:	add.l	%d1,%d0
	subq.w	#1,%d3
	bra.s	2b

	.globl	__divsi3
	.type	__divsi3,@function
__divsi3:
	move.l	8(%sp),%d1
	bpl.s	1f
	neg.l	%d1
1:	move.l	4(%sp),%d0
	bpl.s	2f
	neg.l	%d0
2:	bsr	udiv_loaded
	tst.b	4(%sp)
	bpl.s	3f
	neg.l	%d0
3:	tst.b	8(%sp)
	bpl.s	4f
	neg.l	%d0
4:	rts

	.globl	__modsi3
	.type	__modsi3,@function
__modsi3:
	move.l	8(%sp),%d1
	bpl.s	1f
	neg.l	%d1
1:	move.l	4(%sp),%d0
	bpl.s	2f
	neg.l	%d0
2:	bsr	umod_loaded
	tst.b	4(%sp)
	bpl.s	3f
	neg.l	%d0
3:	rts

	.section .note.GNU-stack,"",@progbits
