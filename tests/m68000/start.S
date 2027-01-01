| SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
	.text
	.globl	_start
	.long	0xffff0,start
	.set	v,0x500
	.rept	62
	.long	v
	.set	v,v+4
	.endr
	.org	0x600
_start:
start:	move.w	#0x0000,%sr		| user mode, like a normal program
	lea	0xfe000,%sp		| exceptions have the stack above this
	jsr	main
	move.l	%d0,-(%sp)
	jsr	exit
	.section .note.GNU-stack,"",@progbits
