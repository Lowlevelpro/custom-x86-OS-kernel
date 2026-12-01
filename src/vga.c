/* vga.c -- talks to the VGA text-mode framebuffer.
 *
 * In text mode, the VGA card exposes a simple memory-mapped grid at
 * physical address 0xB8000: 80 columns x 25 rows, two bytes per cell
 * (an ASCII character byte + a color-attribute byte). No graphics
 * mode setup needed -- BIOS/GRUB already leaves us in this mode.
 */
#include "vga.h"
#include "io.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((uint16_t*)0xB8000)

static uint16_t *const vga_buffer = VGA_MEMORY;
static size_t vga_row;
static size_t vga_col;
static uint8_t vga_color;

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    return fg | (bg << 4);
}

static inline uint16_t vga_entry(unsigned char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

/* Move the blinking hardware cursor to match our logical position, by
   writing to the CRT controller's index/data ports. This is what makes
   the cursor actually visible and in the right place, distinct from just
   drawing text. */
static void vga_move_cursor(void) {
    uint16_t pos = vga_row * VGA_WIDTH + vga_col;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

void vga_set_color(enum vga_color fg, enum vga_color bg) {
    vga_color = vga_entry_color(fg, bg);
}

void vga_clear(void) {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = vga_entry(' ', vga_color);
        }
    }
    vga_row = 0;
    vga_col = 0;
    vga_move_cursor();
}

void vga_init(void) {
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_clear();
}

/* Scroll everything up one line, e.g. when we hit the bottom of the
   screen. We copy each row over the one above it, then blank the last
   row. There's no hardware scroll in this simple setup, just brute force. */
static void vga_scroll(void) {
    for (size_t y = 1; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[(y - 1) * VGA_WIDTH + x] = vga_buffer[y * VGA_WIDTH + x];
        }
    }
    for (size_t x = 0; x < VGA_WIDTH; x++) {
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = vga_entry(' ', vga_color);
    }
    vga_row = VGA_HEIGHT - 1;
}

void vga_putchar(char c) {
    if (c == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (c == '\r') {
        vga_col = 0;
    } else if (c == '\b') {
        if (vga_col > 0) {
            vga_col--;
            vga_buffer[vga_row * VGA_WIDTH + vga_col] = vga_entry(' ', vga_color);
        }
    } else {
        vga_buffer[vga_row * VGA_WIDTH + vga_col] = vga_entry((unsigned char)c, vga_color);
        vga_col++;
    }

    if (vga_col >= VGA_WIDTH) {
        vga_col = 0;
        vga_row++;
    }
    if (vga_row >= VGA_HEIGHT) {
        vga_scroll();
    }
    vga_move_cursor();
}

void vga_write(const char *str) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        vga_putchar(str[i]);
    }
}

void vga_write_dec(uint32_t n) {
    char buf[11]; /* max 10 digits for a 32-bit number + null terminator */
    int i = 10;
    buf[i--] = '\0';
    if (n == 0) {
        buf[i--] = '0';
    } else {
        while (n > 0) {
            buf[i--] = '0' + (n % 10);
            n /= 10;
        }
    }
    vga_write(&buf[i + 1]);
}

void vga_write_hex(uint32_t n) {
    const char *hex_digits = "0123456789ABCDEF";
    char buf[11] = "0x00000000";
    for (int i = 9; i >= 2; i--) {
        buf[i] = hex_digits[n & 0xF];
        n >>= 4;
    }
    vga_write(buf);
}
