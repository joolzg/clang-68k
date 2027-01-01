| SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
| One global jump buffer is enough for the games
	.text
	.globl	bench_setjmp, bench_longjmp
bench_setjmp:
	move.l	(%sp),buffer
	movem.l	%d2-%d7/%a2-%a7,buffer+4
	moveq	#0,%d0
	rts
bench_longjmp:
	movem.l	buffer+4,%d2-%d7/%a2-%a7
	move.l	buffer,(%sp)
	moveq	#1,%d0
	rts
	.lcomm	buffer,52
	.section .note.GNU-stack,"",@progbits
