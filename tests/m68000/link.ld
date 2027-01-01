/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
ENTRY(_start)
SECTIONS
{
  . = 0;
  .text : { KEEP(*start.o(.text)) *(.text .text.* .rodata .rodata.*) . = ALIGN(4); }
  .data : { *(.data .data.*) . = ALIGN(4); }
  .bss : { *(.bss .bss.* COMMON) }
  /DISCARD/ : { *(.eh_frame .comment .note*) }
}
