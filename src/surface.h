/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_SURFACE_H
#define SAMPLETERM_SURFACE_H
#include <string.h>

/* Fixed control-surface note numbers seen on the 16 pads, in panel order. */
static inline int pad_index(int note)
{
    static const unsigned char notes[16] = {
        37, 36, 42, 82, 40, 38, 46, 44, 48, 47, 45, 43, 49, 55, 51, 53
    };
    for (unsigned i = 0; i < sizeof notes; ++i)
        if (note == notes[i]) return (int)i;
    return -1;
}

struct parser {
    unsigned char msg[3], filled, running, in_sysex;
};

static inline int feed(struct parser *p, unsigned char byte)
{
    if (byte >= 0xf8) return 0;  /* real-time bytes never interrupt MIDI */
    if (byte & 0x80) {
        p->filled = 0;
        p->in_sysex = byte == 0xf0;
        p->running = byte < 0xf0 ? byte : 0;
        return 0;
    }
    if (!p->running || p->in_sysex) return 0;
    const unsigned type = p->running >> 4;
    const unsigned need = (type == 0xc || type == 0xd) ? 1 : 2;
    p->msg[0] = p->running;
    p->msg[1 + p->filled++] = byte;
    if (p->filled != need) return 0;
    if (need == 1) p->msg[2] = 0;
    p->filled = 0;
    return 1;
}

/* Device wire format: Akai vendor header, RGB-set command, pad index, 7-bit R/G/B. */
static inline void pad_color_msg(unsigned char out[12], int pad, int red, int green, int blue)
{
    const unsigned char message[12] = {
        0xf0, 0x47, 0x7f, 0x5c, 0x65, 0x00, 0x04,
        (unsigned char)(pad==16?16:(pad & 15)), (unsigned char)(red & 127),
        (unsigned char)(green & 127), (unsigned char)(blue & 127), 0xf7
    };
    memcpy(out, message, sizeof message);
}
#endif
