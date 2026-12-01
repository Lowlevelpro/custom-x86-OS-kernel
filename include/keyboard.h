#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "kernel.h"

void keyboard_init(void);

/* Blocking read of the next character typed (halts the CPU between
   keystrokes rather than busy-waiting). Handles backspace/enter, but
   returns printable characters as plain ASCII. */
char keyboard_getchar(void);

#endif
