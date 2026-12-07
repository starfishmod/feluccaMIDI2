/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <assert.h>
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define FELUCCA_USB_MIDI2 1
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#include "../firmware/bsp/chip/usb.c"
#if FELUCCA_OTA
static uint32_t ota_now_ms(void) { return 0; }
static void ota_idle(void) { }
#endif

int main(void)
{
    uint32_t i, found = 0;
    const uint8_t *d = CFG_DESC_PLAIN;
    assert((d[2] | d[3] << 8) == sizeof CFG_DESC_PLAIN);
    for (i = 0; i < sizeof CFG_DESC_PLAIN; i += d[i]) {
        assert(d[i] >= 2 && i + d[i] <= sizeof CFG_DESC_PLAIN);
        if (d[i + 1] == 4 && d[i + 2] == 1 && d[i + 3] == 0)
            assert(d[i + 14] == 37 && d[i + 15] == 0);
        if (d[i + 1] == 4 && d[i + 2] == 1 && d[i + 3] == 1) {
            assert(d[i + 4] == 2 && d[i + 6] == 3);
            assert(d[i + 9] == 7 && d[i + 13] == 2);
            assert(d[i + 14] == 7 && d[i + 15] == 0);
            assert(d[i + 16] == 7 && d[i + 18] == 0x01 && d[i + 19] == 2);
            assert(d[i + 23] == 5 && d[i + 24] == 0x25 && d[i + 25] == 2 && d[i + 27] == 1);
            assert(d[i + 28] == 7 && d[i + 30] == 0x81 && d[i + 31] == 2);
            assert(d[i + 35] == 5 && d[i + 36] == 0x25 && d[i + 37] == 2 && d[i + 39] == 1);
            found++;
        }
    }
    assert(found == 1 && sizeof GTB_DESC == 18 && GTB_DESC[4] == 0);
    assert(GTB_DESC[9] == 0 && GTB_DESC[10] == 0 && GTB_DESC[11] == 1 && GTB_DESC[13] == 0x11);
    midi_alt = 1;
    { const uint8_t a[] = {0, 0x3c, 0x90, 0x40};
      const uint8_t b[] = {0, 0, 0, 0x80};
      assert(ep1_take(a, sizeof a) && mi_w == 0);
      assert(ep1_take(b, sizeof b) && mi_w == 1);
      assert(midi_in_q[0] == 0x40903c00u && midi_in_q2[0] == 0x80000000u && midi_in_is_ump[0]); }
    ump_input_word(0x41903c00u); ump_input_word(0x80000000u);
    assert(mi_w == 1);
    ump_input_word(0x30042224u); ump_input_word(0x357d0000u);
    assert(usb.uboot_req);
    ump_input_word(0xf0000101u); ump_input_word(0x1fu); ump_input_word(0); ump_input_word(0);
    assert(ur_w - ur_r == 5 && ump_reply[0][0] == 0xf0010101u);
    assert(ump_tx_fill() == 64 && ur_w - ur_r == 1);
    assert(ump_tx_fill() == 16 && ur_w == ur_r);
    ump_input_word(0xf010ff03u); ump_input_word(0); ump_input_word(0); ump_input_word(0);
    assert(ur_w - ur_r == 2 && ump_reply[5][0] == 0xf0118003u);
    ur_r = ur_w;
    ump_input_word(0xf0050103u); ump_input_word(0); ump_input_word(0); ump_input_word(0);
    assert(ump_reply[ur_r % UMP_REPLY_N][0] == 0xf0060200u);
    ur_r = ur_w;
    ump_input_word(0xf0100103u); ump_input_word(0); ump_input_word(0); ump_input_word(0);
    assert(ur_w == ur_r);
    ump_input_word(0xf0000101u); ump_input_word(1u); ump_input_word(0); ump_input_word(0);
    assert(ur_w - ur_r == 1 && ump_reply[ur_r % UMP_REPLY_N][1] == 0x81000200u);
    ur_r = ur_w;
    usb.config = 1;
    assert(midi_out_try(0x7f3c9009u));
    assert(ump_tx_fill() == 8);
    assert(ep1tx[3] == 0x40 && ep1tx[2] == 0x90 && ep1tx[1] == 0x3c && ep1tx[6] == 0xff && ep1tx[7] == 0xff);
    { uint32_t n = 0;
      ump_send_legacy(&n, 0x2422f004u);
      ump_send_legacy(&n, 0x00f77d06u);
      assert(n == 16 && ep1tx[3] == 0x30 && ep1tx[2] == 0x12 && ep1tx[1] == 0x22 && ep1tx[0] == 0x24);
      assert(ep1tx[11] == 0x30 && ep1tx[10] == 0x31 && ep1tx[9] == 0x7d && !ump_sx_tx); }
    { uint32_t n = 0;
      ump_send_legacy(&n, 0x4007b00bu);
      ump_send_legacy(&n, 0x4000e00eu);
      assert(n == 16 && ep1tx[7] == 0x80 && ep1tx[6] == 0);
      assert(ep1tx[15] == 0x80 && ep1tx[14] == 0); }
    mo_r = mo_w = 0;
    for (i = 0; i < MQ; i++) assert(midi_out_try(0x7f3c9009u));
    assert(!midi_out_try(0x7f3c9009u));
    assert(ump_tx_fill() == 64 && mo_w - mo_r == MQ - 8);
    assert(midi_out_try(0x7f3c9009u));
#if FELUCCA_OTA
    mo_r = mo_w;
    { const uint8_t sx[] = {0xf0, 0x22, 0x24, 0x35, 0x7d, 0xf7};
      assert(ota_wire_send(sx, sizeof sx) == 0);
      assert(ump_tx_fill() == 16 && so_r == so_w);
      assert(ep1tx[2] == 0x12 && ep1tx[10] == 0x32 && !ump_sx_tx); }
#endif
    ur_w = ur_r + 13;
    { const uint8_t input[4] = {0, 0, 0, 0}; assert(!ep1_take(input, sizeof input)); }
    ur_r = ur_w;
    return 0;
}