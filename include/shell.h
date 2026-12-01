#ifndef SHELL_H
#define SHELL_H

/* Runs forever, reading a line at a time from the keyboard and
   dispatching to built-in commands. This is the closest thing our
   kernel has to a "userspace" -- everything still runs in ring 0. */
void shell_run(void);

#endif
