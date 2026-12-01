/* shell.c -- a tiny command-line shell.
 *
 * Nothing fancy: read characters until Enter, echoing to the screen and
 * handling backspace, then compare the resulting line against a short
 * list of built-in commands. There's no concept of external programs --
 * that would need a filesystem and a way to load + execute code, both
 * good next projects once this foundation feels solid.
 */
#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "string.h"
#include "memory.h"
#include "timer.h"

#define LINE_MAX 128

static void print_prompt(void) {
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_write("myos> ");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
}

static void read_line(char *buf, size_t max_len) {
    size_t len = 0;
    while (1) {
        char c = keyboard_getchar();
        if (c == '\n') {
            vga_putchar('\n');
            buf[len] = '\0';
            return;
        } else if (c == '\b') {
            if (len > 0) {
                len--;
                vga_putchar('\b');
            }
        } else if (len + 1 < max_len) {
            buf[len++] = c;
            vga_putchar(c);
        }
    }
}

static void cmd_help(void) {
    vga_write("Available commands:\n");
    vga_write("  help     - show this list\n");
    vga_write("  clear    - clear the screen\n");
    vga_write("  echo ... - print the given text back\n");
    vga_write("  meminfo  - show heap usage\n");
    vga_write("  uptime   - show timer ticks since boot\n");
    vga_write("  reboot   - restart the machine\n");
}

static void cmd_meminfo(void) {
    uint32_t total = memory_total();
    uint32_t used = memory_used();
    vga_write("Heap total: ");
    vga_write_dec(total);
    vga_write(" bytes\nHeap used:  ");
    vga_write_dec(used);
    vga_write(" bytes\nHeap free:  ");
    vga_write_dec(total - used);
    vga_write(" bytes\n");
}

static void cmd_uptime(void) {
    vga_write("Ticks since boot: ");
    vga_write_dec(timer_get_ticks());
    vga_write("\n");
}

/* Ask the keyboard controller to pulse the CPU reset line -- the classic
   trick for a software reboot on real x86 hardware, still honoured by
   QEMU. */
static void cmd_reboot(void) {
    uint8_t good = 0x02;
    while (good & 0x02) {
        __asm__ volatile ("inb $0x64, %0" : "=a"(good));
    }
    __asm__ volatile ("outb %0, $0x64" : : "a"((uint8_t)0xFE));
    for (;;) __asm__ volatile ("hlt");
}

static void dispatch(char *line) {
    if (line[0] == '\0') return;

    if (k_strcmp(line, "help") == 0) {
        cmd_help();
    } else if (k_strcmp(line, "clear") == 0) {
        vga_clear();
    } else if (k_strncmp(line, "echo ", 5) == 0) {
        vga_write(line + 5);
        vga_write("\n");
    } else if (k_strcmp(line, "meminfo") == 0) {
        cmd_meminfo();
    } else if (k_strcmp(line, "uptime") == 0) {
        cmd_uptime();
    } else if (k_strcmp(line, "reboot") == 0) {
        cmd_reboot();
    } else {
        vga_write("Unknown command: ");
        vga_write(line);
        vga_write("\n(type 'help' for a list of commands)\n");
    }
}

void shell_run(void) {
    char line[LINE_MAX];
    while (1) {
        print_prompt();
        read_line(line, LINE_MAX);
        dispatch(line);
    }
}
