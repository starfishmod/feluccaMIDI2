/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <assert.h>
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#include "../firmware/bsp/chip/usb.c"

int main(void)
{
    uint32_t i;
    fm1_ms = 42;
    assert(midi_enqueue_ump(0x40903c00u, 0x80000000u));
    assert(mi_w == 1 && midi_in_q[0] == 0x40903c00u && midi_in_q2[0] == 0x80000000u);
    assert(midi_in_is_ump[0] == 1 && midi_in_source[0] == 1 && midi_in_ms[0] == 42);
    mi_r = mi_w;
    for (i = 0; i < MQ - 1; i++) {
        assert(midi_enqueue(0x1234, 2));
        mi_r = mi_w;
    }
    assert(midi_enqueue(0x5678, 2));
    assert(midi_in_is_ump[0] == 0 && midi_in_source[0] == 2);
    mi_r = mi_w;
    for (i = 0; i < MQ; i++)
        assert(midi_enqueue_ump(i, ~i));
    assert(!midi_enqueue_ump(0, 0) && midi_in_overflow && mi_w - mi_r == MQ);
    return 0;
}