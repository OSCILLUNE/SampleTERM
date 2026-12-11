/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_PANEL_INPUT_H
#define SAMPLETERM_PANEL_INPUT_H
#include <stdint.h>
#include <time.h>
#include "terminal.h"
#include "surface.h"
#include "pad_keys.h"
#include "quick_diag.h"
#include "samplecheck.h"

#define HELP_PAGES 11
enum overlay { OVERLAY_NONE, OVERLAY_HELP, OVERLAY_ABOUT, OVERLAY_POWER, OVERLAY_POWER_ERROR, OVERLAY_STOPPING, OVERLAY_EGG, OVERLAY_PAD_MAP, OVERLAY_DIAG_MENU, OVERLAY_DIAG_SYSTEM, OVERLAY_DIAG_PADS, OVERLAY_CHECK_KEYS, OVERLAY_CHECK_LCD, OVERLAY_CHECK_AUDIO, OVERLAY_CHECK_NET, OVERLAY_CHECK_STORAGE, OVERLAY_CHECK_USB };
enum sd_badge { SD_BADGE_NONE, SD_BADGE_RW, SD_BADGE_RO };
struct viewport {
    unsigned fader, bank, help_page, theme, command_index;
    int command_open;
    int font_size, ctrl, power_select;
    enum overlay overlay;
    const char *toast;
    struct timespec toast_until;
    uint64_t erase_next;
    unsigned char pad_down[16];
    unsigned diag_select;
    struct diag_pads diag_pads;
    struct check_panel check_panel;
    unsigned check_lcd, lcd_help_off, storage_page;
    unsigned net_page, net_offset, net_probe, audio_input;
    unsigned splash_ms;
    enum sd_badge sd_badge;
};
enum { CURSOR_LEFT=256, CURSOR_RIGHT, CURSOR_UP, CURSOR_DOWN, REQUEST_POWEROFF, EXPORT_TEXT, EXPORT_SCREEN, CYCLE_THEME, INSERT_COMMAND, CYCLE_PAD_LIGHTS, REQUEST_EXIT, CHECK_AUDIO_PLAY, CHECK_AUDIO_MIC, CHECK_AUDIO_NEXT, CHECK_AUDIO_STOP, CHECK_NET_START, CHECK_NET_STOP, EXPORT_ALL, CYCLE_LED_DIE };
static void help_step(struct viewport *v,int delta) {
    v->help_page=(unsigned)((int)v->help_page+HELP_PAGES+delta)%HELP_PAGES;
}
enum { ERASE_DELAY_MS=600, ERASE_INTERVAL_MS=65 };
static inline int panel_repeat(struct viewport *v,uint64_t now) {
    if(v->overlay!=OVERLAY_NONE || v->command_open)v->erase_next=0;
    if(!v->erase_next || now<v->erase_next)return -1;
    v->erase_next=now+ERASE_INTERVAL_MS;
    return 127;
}
static inline int panel_timeout(const struct viewport *v,uint64_t now,int limit) {
    if(!v->erase_next)return limit;
    if(v->erase_next<=now)return 0;
    uint64_t wait=v->erase_next-now;
    return wait<(uint64_t)limit?(int)wait:limit;
}
static inline int panel_rear_power(struct viewport *view) {
    if(view->overlay!=OVERLAY_NONE)return 0;
    view->command_open=0;view->power_select=0;view->erase_next=0;
    view->overlay=OVERLAY_POWER;
    return 1;
}
static int accept_midi(struct term *t, struct parser *p, unsigned char c, unsigned char *down, struct viewport *view, uint64_t now) {
    if(!feed(p,c)) return -1;
    int st=p->msg[0], k=p->msg[1], v=p->msg[2];
    if(view->overlay>=OVERLAY_DIAG_MENU && st==0xb0) {
        if(k==100 && v && view->overlay==OVERLAY_DIAG_MENU)
            view->diag_select=(view->diag_select+CHECK_COUNT+(v<=64?1:-1))%CHECK_COUNT;
        else if(k==100 && v && view->overlay==OVERLAY_CHECK_STORAGE)
            view->storage_page^=1;
        else if(k==100 && v && view->overlay==OVERLAY_CHECK_LCD)
            view->check_lcd=(view->check_lcd+6+(v<=64?1:-1))%6;
        else if(k==100 && v && view->overlay==OVERLAY_CHECK_NET) {
            if(v<=64 && view->net_offset<255)view->net_offset++;
            if(v>64 && view->net_offset)view->net_offset--;
        } else if(view->overlay==OVERLAY_CHECK_KEYS)check_cc(&view->check_panel,(unsigned)k,(unsigned)v);
        return -1;
    }
    if(st==0xb0 && k==20) {view->fader=(unsigned)v;return -1;}
    if(st==0xb0 && k==16) {
        if(v<=31)view->font_size=2;
        else if(v>=88)view->font_size=0;
        else if(v>=36 && v<=82)view->font_size=1;
        return -1;
    }
    if(st==0xb0 && k==100 && v) {
        if(view->overlay==OVERLAY_POWER) {view->power_select=v<=64;return -1;}
        if(view->overlay==OVERLAY_HELP) {help_step(view,v<=64?1:-1);return -1;}
        if(view->overlay==OVERLAY_NONE) {
            const int delta=v<=64?v:v-128;
            if(view->command_open) {
                int next=((int)view->command_index+delta)%COMMAND_COUNT;
                view->command_index=(unsigned)(next<0?next+COMMAND_COUNT:next);
                return -1;
            }
            return term_input(t,TERM_ROTATE,delta);
        }
        return -1;
    }
    /* Pads are on MIDI channel 10; button note numbers can overlap. */
    if(st==0x99 || st==0x89) {
        int pad=pad_index(k);
        if(pad<0)return -1;
        int press=st==0x99 && v!=0, was=view->pad_down[pad];
        view->pad_down[pad]=press;
        if(!press || was)return -1;
        if(view->overlay==OVERLAY_DIAG_PADS) {
            diag_pad_hit(&view->diag_pads,(unsigned)pad,(unsigned)v,now);
            return -1;
        }
        if(view->overlay==OVERLAY_PAD_MAP) {
            view->overlay=OVERLAY_NONE;
            return pad_byte(view->bank,t->shift,0,(unsigned)pad);
        }
        return view->overlay==OVERLAY_NONE ? pad_byte(view->bank,t->shift,view->ctrl,(unsigned)pad) : -1;
    }
    if(st!=0x90 && st!=0x80) return -1;
    int press=st==0x90 && v!=0, was=down[k]; down[k]=press;
    if(view->overlay==OVERLAY_CHECK_KEYS && press!=was &&
       (!press || !(t->shift && (k==6 || k==81 || k==12 || k==13 || k==14))))
        check_key(&view->check_panel,(unsigned)k,press);
    if(k==49) return term_input(t,TERM_SHIFT,press);
    if(k==1) {view->ctrl=press;return -1;}
    if(k==9 && !press)view->erase_next=0;
    if(!press || was) return -1;
    if(view->overlay==OVERLAY_STOPPING)return -1;
    if(view->overlay>=OVERLAY_DIAG_MENU) {
        if(t->shift && k==81)return REQUEST_EXIT;
        if(t->shift && k==12)return EXPORT_TEXT;
        if(t->shift && k==13)return EXPORT_SCREEN;
        if(t->shift && k==14)return EXPORT_ALL;
        if(t->shift && k==6) {
            view->overlay=view->overlay==OVERLAY_CHECK_KEYS?OVERLAY_DIAG_MENU:OVERLAY_NONE;
            return -1;
        }
        if(view->overlay==OVERLAY_CHECK_KEYS)return -1; /* STOP is testable here */
        if(k==81) {
            if(view->overlay==OVERLAY_CHECK_AUDIO) {
                view->overlay=OVERLAY_DIAG_MENU;
                return CHECK_AUDIO_STOP;
            }
            view->overlay=view->overlay==OVERLAY_DIAG_MENU?OVERLAY_NONE:OVERLAY_DIAG_MENU;
        } else if(view->overlay==OVERLAY_DIAG_MENU) {
            if(k==54 || k==74)view->diag_select=(view->diag_select+1)%CHECK_COUNT;
            else if(k==55 || k==75)view->diag_select=(view->diag_select+CHECK_COUNT-1)%CHECK_COUNT;
            else if(k==82 || k==111) {
                static const enum overlay screens[CHECK_COUNT]={
                    OVERLAY_DIAG_SYSTEM, OVERLAY_DIAG_PADS, OVERLAY_CHECK_KEYS, OVERLAY_CHECK_LCD,
                    OVERLAY_CHECK_AUDIO, OVERLAY_CHECK_NET, OVERLAY_CHECK_STORAGE, OVERLAY_CHECK_USB
                };
                view->overlay=screens[view->diag_select];
            }
        } else if(view->overlay==OVERLAY_CHECK_STORAGE && (k==12 || k==82 || k==111))view->storage_page^=1;
        else if(view->overlay==OVERLAY_DIAG_PADS && k==12)view->diag_pads=(struct diag_pads){0};
        else if(view->overlay==OVERLAY_CHECK_LCD) {
            if(k==82 || k==111)view->check_lcd=(view->check_lcd+1)%6;
            else if(k==12)view->lcd_help_off^=1;
        } else if(view->overlay==OVERLAY_CHECK_NET) {
            if(k==12){view->net_page=(view->net_page+1)%NET_PAGES;view->net_offset=0;}
            else if(k==14 && view->net_page==NET_PROBES)return CHECK_NET_STOP;
            else if(k==13 && view->net_page==NET_PROBES){
                view->net_probe=(view->net_probe+1)%NET_PROBE_COUNT;view->net_offset=0;
            } else if((k==82 || k==111) && view->net_page==NET_PROBES)return CHECK_NET_START;
            else if(k==54 && view->net_offset<255)view->net_offset++;
            else if(k==55 && view->net_offset)view->net_offset--;
        }
        else if(view->overlay==OVERLAY_CHECK_AUDIO && k==82)return CHECK_AUDIO_PLAY;
        else if(view->overlay==OVERLAY_CHECK_AUDIO && k==13)return CHECK_AUDIO_MIC;
        else if(view->overlay==OVERLAY_CHECK_AUDIO && k==12)return CHECK_AUDIO_NEXT;
        return -1;
    }
    if(t->shift && k==6 && view->overlay==OVERLAY_NONE) {
        view->erase_next=0;
        view->command_open=0;
        view->toast=NULL;
        view->diag_select=0;
        view->overlay=OVERLAY_DIAG_MENU;
        return -1;
    }
    if(view->overlay==OVERLAY_PAD_MAP) {
        if(k==81 || k==82 || (k==35 && t->shift))view->overlay=OVERLAY_NONE;
        return -1;
    }
    if(t->shift && k==35 && view->overlay==OVERLAY_NONE) {
        view->erase_next=0;
        view->command_open=0;
        view->toast=NULL;
        view->overlay=OVERLAY_PAD_MAP;
        return -1;
    }
    if(view->overlay!=OVERLAY_POWER && view->overlay!=OVERLAY_POWER_ERROR && t->shift) {
        if(k==12)return EXPORT_TEXT;
        if(k==13)return EXPORT_SCREEN;
        if(k==14) {
            view->overlay=view->overlay==OVERLAY_EGG?OVERLAY_NONE:OVERLAY_EGG;
            return -1;
        }
    }
    if(view->overlay==OVERLAY_EGG) {
        if(k==14 || k==81)view->overlay=OVERLAY_NONE;
        return -1;
    }
    if(view->overlay==OVERLAY_POWER) {
        if(k==14 || k==81) view->overlay=OVERLAY_NONE;
        else if(k==82 || (k==111 && view->power_select))return REQUEST_POWEROFF;
        else if(k==111)view->overlay=OVERLAY_NONE;
        return -1;
    }
    if(view->overlay==OVERLAY_POWER_ERROR) {
        if(k==81)view->overlay=OVERLAY_NONE;
        else if(k==14){view->power_select=0;view->overlay=OVERLAY_POWER;}
        return -1;
    }
    if(view->overlay==OVERLAY_HELP) {
        if(k==12 || k==81) view->overlay=OVERLAY_NONE;
        else if(k==54 || k==111) help_step(view,1);
        else if(k==55) help_step(view,-1);
        return -1;
    }
    if(view->overlay==OVERLAY_ABOUT) {
        if(k==13 || k==81)view->overlay=OVERLAY_NONE;
        return -1;
    }
    switch(k) {
    case 11: return view->command_open?-1:'\t'; /* NOTE REPEAT */
    case 7: return view->command_open?-1:'/';    /* SEQ */
    case 0: return view->command_open?-1:'-';    /* KNOB FX */
    case 6: view->erase_next=0; view->command_open=!view->command_open;view->toast=NULL;return -1;
    case 36: return t->shift?CYCLE_LED_DIE:CYCLE_PAD_LIGHTS;
    case 53: return CYCLE_THEME;
    case 12: view->command_open=0;view->help_page=0;view->overlay=OVERLAY_HELP;return -1;
    case 13: view->command_open=0;view->overlay=OVERLAY_ABOUT;return -1;
    case 14: (void)panel_rear_power(view);return -1;
    case 111:
        if(view->command_open){view->command_open=0;return INSERT_COMMAND;}
        return pad_ctrl(term_input(t,TERM_DATA,0),view->ctrl);
    case 35: view->bank=(view->bank+1)%PAD_BANK_COUNT;return -1;
    case 75: return CURSOR_UP;
    case 43: return 3; /* MUTE: Ctrl+C */
    case 40: return 18; /* 16 LEVELS: Ctrl+R */
    case 74: return CURSOR_DOWN;
    case 82:
        if(view->command_open){view->command_open=0;return -1;}
        return term_input(t,TERM_PLAY,0);
    case 9:
        if(!view->command_open)view->erase_next=now+ERASE_DELAY_MS;
        return term_input(t,TERM_BACKSPACE,0);
    case 55: return CURSOR_LEFT;
    case 54: return CURSOR_RIGHT;
    case 81: if(t->shift)return REQUEST_EXIT; return pad_ctrl(32,view->ctrl);
    }
    return -1;
}
#endif
