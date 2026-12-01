/* timer.c -- Programmable Interval Timer (PIT) driver.
 *
 * The PIT is old hardware (predates protected mode) that just counts
 * down a 16-bit register at a fixed 1.193182 MHz and fires IRQ0 each
 * time it hits zero. By loading a smaller starting count we can make it
 * fire more often, giving us a configurable-frequency heartbeat -- our
 * only source of "how much time has passed" until we add something
 * fancier like the APIC timer.
 */
#include "timer.h"
#include "idt.h"
#include "io.h"

#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_BASE_FREQUENCY 1193182

static volatile uint32_t tick_count = 0;

static void timer_callback(registers_t *regs) {
    (void)regs;
    tick_count++;
}

void timer_init(uint32_t frequency_hz) {
    idt_register_handler(0, timer_callback);

    uint32_t divisor = PIT_BASE_FREQUENCY / frequency_hz;

    outb(PIT_COMMAND, 0x36);          /* channel 0, lobyte/hibyte, mode 3 (square wave) */
    outb(PIT_CHANNEL0, divisor & 0xFF);
    outb(PIT_CHANNEL0, (divisor >> 8) & 0xFF);
}

uint32_t timer_get_ticks(void) {
    return tick_count;
}

void timer_sleep(uint32_t ticks) {
    uint32_t target = tick_count + ticks;
    while (tick_count < target) {
        __asm__ volatile ("hlt"); /* halt until the next interrupt, saving power */
    }
}
