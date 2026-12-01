/* keyboard.c -- PS/2 keyboard driver.
 *
 * The keyboard controller raises IRQ1 whenever a key changes state and
 * leaves a one-byte "scancode" waiting at I/O port 0x60. This is *not*
 * ASCII -- it identifies a physical key and whether it was pressed or
 * released (release = same code with the top bit set), using an old
 * layout called "scancode set 1". We translate that into ASCII using a
 * lookup table and buffer the results for whoever calls keyboard_getchar.
 */
#include "keyboard.h"
#include "idt.h"
#include "io.h"

#define KBD_DATA_PORT 0x60

/* Scancode set 1 -> ASCII, unshifted (US QWERTY layout). Index is the
   scancode; 0 means "no ASCII equivalent" (e.g. Ctrl, arrow keys). */
static const char scancode_ascii[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, /* left ctrl */
    'a','s','d','f','g','h','j','k','l',';','\'','`',
    0, /* left shift */
    '\\','z','x','c','v','b','n','m',',','.','/',
    0, /* right shift */
    '*',
    0, /* alt */
    ' ',
    0, /* caps lock */
    /* function keys, numpad etc. below: not handled */
};

static const char scancode_ascii_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,
    'A','S','D','F','G','H','J','K','L',':','"','~',
    0,
    '|','Z','X','C','V','B','N','M','<','>','?',
    0,
    '*',
    0,
    ' ',
    0,
};

#define KBD_BUFFER_SIZE 256
static char kbd_buffer[KBD_BUFFER_SIZE];
static volatile uint32_t kbd_head = 0;
static volatile uint32_t kbd_tail = 0;
static int shift_held = 0;

static void kbd_buffer_push(char c) {
    uint32_t next = (kbd_head + 1) % KBD_BUFFER_SIZE;
    if (next != kbd_tail) { /* drop the byte if the buffer is full */
        kbd_buffer[kbd_head] = c;
        kbd_head = next;
    }
}

static void keyboard_callback(registers_t *regs) {
    (void)regs;
    uint8_t scancode = inb(KBD_DATA_PORT);

    if (scancode == 0x2A || scancode == 0x36) { shift_held = 1; return; }
    if (scancode == 0xAA || scancode == 0xB6) { shift_held = 0; return; }

    if (scancode & 0x80) return; /* key release for anything else: ignore */

    if (scancode < 128) {
        char c = shift_held ? scancode_ascii_shift[scancode] : scancode_ascii[scancode];
        if (c != 0) kbd_buffer_push(c);
    }
}

void keyboard_init(void) {
    idt_register_handler(1, keyboard_callback);
}

char keyboard_getchar(void) {
    while (kbd_head == kbd_tail) {
        __asm__ volatile ("hlt"); /* nothing typed yet -- sleep until an interrupt wakes us */
    }
    char c = kbd_buffer[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUFFER_SIZE;
    return c;
}
