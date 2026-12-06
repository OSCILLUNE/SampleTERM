/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_PAD_LIGHTS_H
#define SAMPLETERM_PAD_LIGHTS_H

enum { PAD_LIGHT_COUNT=16, PAD_LIGHT_FRAME=16*12, PAD_LIGHT_MS=80 };
enum pad_light_mode { LIGHT_RAINBOW, LIGHT_PASTEL, LIGHT_COMET, LIGHT_OFF, LIGHT_COUNT };
static const char *const pad_light_labels[LIGHT_COUNT]={
    "Pads: Rainbow wave","Pads: Pastel sweep","Pads: Comet","Pads: Off"
};
struct pad_lights {
    unsigned mode, frame;
    uint64_t next;
    size_t off, count;
    unsigned char bytes[PAD_LIGHT_FRAME];
};
struct pad_rgb { unsigned r,g,b; };

static uint64_t light_ms(void) {
    struct timespec ts;
    if(clock_gettime(CLOCK_MONOTONIC,&ts)!=0)return 0;
    return (uint64_t)ts.tv_sec*1000u+(unsigned)ts.tv_nsec/1000000u;
}

static struct pad_rgb hue_color(unsigned hue,unsigned low,unsigned high) {
    const unsigned step=(hue%128u)*(high-low)/127u;
    const unsigned rising=low+step, falling=high-step;
    switch((hue/128u)%6u) {
    case 0: return (struct pad_rgb){high,rising,low};
    case 1: return (struct pad_rgb){falling,high,low};
    case 2: return (struct pad_rgb){low,high,rising};
    case 3: return (struct pad_rgb){low,falling,high};
    case 4: return (struct pad_rgb){rising,low,high};
    default:return (struct pad_rgb){high,low,falling};
    }
}

static struct pad_rgb pad_light_pixel(unsigned mode,unsigned frame,unsigned pad) {
    if(mode==LIGHT_RAINBOW) return hue_color(frame*9u+pad*48u,1,57);
    if(mode==LIGHT_PASTEL) return hue_color(frame*6u+pad*27u,20,55);
    if(mode==LIGHT_COMET) {
        static const unsigned tail[]={63,45,24,10};
        const unsigned p=(frame/2u)%PAD_LIGHT_COUNT;
        const unsigned d=(p+PAD_LIGHT_COUNT-pad)%PAD_LIGHT_COUNT;
        if(d<sizeof tail/sizeof *tail)return hue_color(frame*11u+pad*17u,2,tail[d]);
    }
    return (struct pad_rgb){0,0,0};
}

static void pad_lights_send(int fd,struct pad_lights *l) {
    if(l->off>=l->count)return;
    const ssize_t n=write(fd,l->bytes+l->off,l->count-l->off);
    if(n>0)l->off+=(size_t)n;
    /* A partial write is retried next tick before any new packet is queued. */
}

static void pad_lights_build(struct pad_lights *l) {
    for(unsigned p=0;p<PAD_LIGHT_COUNT;p++) {
        const struct pad_rgb c=pad_light_pixel(l->mode,l->frame,p);
        pad_color_msg(l->bytes+p*12,(int)p,(int)c.r,(int)c.g,(int)c.b);
    }
    l->off=0;
    l->count=sizeof l->bytes;
}

static void pad_lights_tick(int fd,struct pad_lights *l) {
    if(fd<0)return;
    pad_lights_send(fd,l);
    if(l->off<l->count)return;
    const uint64_t now=light_ms();
    if(l->next>now && l->next-now>250u && l->mode!=LIGHT_OFF)l->next=now;
    if(now<l->next)return;
    pad_lights_build(l);
    ++l->frame;
    l->next=l->mode==LIGHT_OFF?UINT64_MAX:now+PAD_LIGHT_MS;
    pad_lights_send(fd,l);
}

static void pad_lights_off(int fd,struct pad_lights *l) {
    if(fd<0)return;
    /* Finish a partially queued frame before sending black, without blocking app exit. */
    l->mode=LIGHT_OFF;l->next=0;
    const uint64_t stop_at=light_ms()+125u;
    for(unsigned attempts=0;attempts<12;attempts++) {
        pad_lights_tick(fd,l);
        if(l->off==l->count && l->next==UINT64_MAX)break;
        if(light_ms()>=stop_at)break;
        const struct timespec gap={.tv_sec=0,.tv_nsec=10000000};
        (void)nanosleep(&gap,NULL);
    }
}
#endif
