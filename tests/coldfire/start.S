| SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
| Start of a ColdFire program without a C library, for user-mode QEMU.
	.text
	.globl	_start, exit, putchar
_start:	jsr	main
	move.l	%d0,-(%sp)
	jsr	exit
exit:	move.l	(4,%sp),%d1
	moveq	#1,%d0
	trap	#0
putchar: lea	(-8,%sp),%sp
	movem.l	%d2-%d3,(%sp)
	moveq	#1,%d1
	lea	(15,%sp),%a0		| the last byte of the argument
	move.l	%a0,%d2
	moveq	#1,%d3
	moveq	#4,%d0
	trap	#0
	movem.l	(%sp),%d2-%d3
	addq.l	#8,%sp
	move.l	(4,%sp),%d0
	rts
	.section .note.GNU-stack,"",@progbits
