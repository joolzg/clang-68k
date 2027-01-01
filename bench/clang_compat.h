/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* clang has no __builtin_setjmp/__builtin_longjmp for M68k yet. */
#pragma once
int bench_setjmp(void) __attribute__((returns_twice));
void bench_longjmp(void) __attribute__((noreturn));
#define __builtin_setjmp(buffer) ((void)(buffer), bench_setjmp())
#define __builtin_longjmp(buffer, value) ((void)(buffer), bench_longjmp())
