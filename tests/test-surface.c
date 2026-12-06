/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "surface.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    struct parser p = {0};
    assert(!feed(&p, 0x90) && !feed(&p, 6) && !feed(&p, 0xf8));
    assert(feed(&p, 127) && p.msg[0] == 0x90 && p.msg[1] == 6 && p.msg[2] == 127);
    assert(!feed(&p, 36) && feed(&p, 127) && p.msg[1] == 36);
    assert(!feed(&p, 0xf0) && !feed(&p, 0x47) && !feed(&p, 0xf7));
    assert(!feed(&p, 7) && !feed(&p, 0xb0) && !feed(&p, 100));
    assert(feed(&p, 1) && p.msg[0] == 0xb0 && p.msg[1] == 100);
    assert(pad_index(37) == 0 && pad_index(53) == 15 && pad_index(6) < 0);
    unsigned char bytes[12];
    pad_color_msg(bytes, 15, 57, 20, 1);
    assert(bytes[0] == 0xf0 && bytes[4] == 0x65 && bytes[7] == 15);
    assert(bytes[8] == 57 && bytes[9] == 20 && bytes[10] == 1 && bytes[11] == 0xf7);
    puts("PASS: MIDI note/CC, running status, SysEx framing, RGB wire format");
}
