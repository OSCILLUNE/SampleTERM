/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdio.h>
enum { COMMAND_COUNT=50 };
#include "panel_input.h"

static struct viewport view;
static struct term t;
static struct parser p;
static unsigned char down[128];

static int ev(int status,int note,int velocity,uint64_t time) {
    assert(accept_midi(&t,&p,(unsigned char)status,down,&view,time)==-1);
    assert(accept_midi(&t,&p,(unsigned char)note,down,&view,time)==-1);
    return accept_midi(&t,&p,(unsigned char)velocity,down,&view,time);
}
static int tap(int note,uint64_t time) {
    int answer=ev(0x90,note,127,time);
    assert(ev(0x80,note,0,time+1)==-1);
    return answer;
}
int main(void) {
    term_init(&t);
    assert(tap(13,1)==-1 && view.overlay==OVERLAY_ABOUT);
    assert(tap(82,3)==-1 && view.overlay==OVERLAY_ABOUT);
    assert(tap(81,5)==-1 && view.overlay==OVERLAY_NONE);
    assert(tap(13,7)==-1 && tap(13,9)==-1 && view.overlay==OVERLAY_NONE);
    assert(ev(0x90,49,127,11)==-1 && tap(14,13)==-1);
    assert(ev(0x80,49,0,15)==-1 && view.overlay==OVERLAY_EGG);
    assert(tap(82,17)==-1 && view.overlay==OVERLAY_EGG);
    assert(tap(81,19)==-1 && view.overlay==OVERLAY_NONE);
    assert(ev(0x90,49,127,21)==-1 && tap(14,23)==-1);
    assert(ev(0x80,49,0,25)==-1 && view.overlay==OVERLAY_EGG);
    assert(tap(14,27)==-1 && view.overlay==OVERLAY_NONE);
    assert(tap(36,28)==CYCLE_PAD_LIGHTS);
    assert(ev(0x90,49,127,30)==-1 && tap(36,32)==CYCLE_LED_DIE);
    assert(ev(0x80,49,0,34)==-1 && tap(36,36)==CYCLE_PAD_LIGHTS);
    for(unsigned b=0;b<PAD_BANK_COUNT;b++) {
        view.bank=b;
        assert(tap(11,10)=='\t');
        assert(tap(7,20)=='/');
        assert(tap(0,30)=='-');
        assert(tap(55,40)==CURSOR_LEFT && tap(54,50)==CURSOR_RIGHT);
    }
    assert(ev(0x90,9,127,1000)==127);
    assert(ev(0x90,9,127,1100)==-1); /* repeated press must not reset the clock */
    assert(panel_repeat(&view,1599)==-1 && panel_timeout(&view,1599,200)==1);
    assert(panel_repeat(&view,1600)==127 && panel_repeat(&view,1664)==-1);
    assert(panel_repeat(&view,1665)==127);
    assert(ev(0x80,9,0,1666)==-1 && panel_repeat(&view,5000)==-1);
    assert(tap(9,5010)==127 && panel_repeat(&view,8000)==-1);
    view.bank=1;
    assert(ev(0x90,49,127,8010)==-1 && tap(35,8020)==-1);
    assert(ev(0x80,49,0,8030)==-1 && view.overlay==OVERLAY_PAD_MAP);
    assert(view.bank==1 && tap(11,8035)==-1 && tap(7,8037)==-1);
    assert(ev(0x99,37,96,8040)=='q' && view.overlay==OVERLAY_NONE);
    assert(ev(0x99,37,96,8050)==-1 && ev(0x89,37,0,8060)==-1);
    assert(ev(0x90,49,127,8070)==-1 && tap(35,8080)==-1);
    assert(ev(0x99,37,96,8090)=='Q' && ev(0x89,37,0,8100)==-1);
    assert(tap(35,8110)==-1 && ev(0x80,49,0,8120)==-1);
    assert(tap(81,8130)==-1 && view.overlay==OVERLAY_NONE && view.bank==1);
    assert(tap(6,8200)==-1 && view.command_open);
    assert(tap(11,8210)==-1 && tap(7,8220)==-1 && tap(0,8230)==-1);
    assert(ev(0x90,9,127,8240)==127 && panel_repeat(&view,9000)==-1);
    assert(ev(0x80,9,0,9001)==-1 && tap(82,9010)==-1 && !view.command_open);
    assert(ev(0x90,49,127,9020)==-1 && tap(81,9030)==REQUEST_EXIT);
    assert(ev(0x80,49,0,9040)==-1);
    assert(ev(0x90,49,127,9100)==-1 && tap(6,9110)==-1);
    assert(ev(0x80,49,0,9120)==-1 && view.overlay==OVERLAY_DIAG_MENU && !view.command_open);
    assert(tap(111,9130)==-1 && view.overlay==OVERLAY_DIAG_SYSTEM);
    assert(tap(12,9132)==-1 && view.overlay==OVERLAY_DIAG_SYSTEM);
    assert(ev(0xb0,100,1,9134)==-1 && view.overlay==OVERLAY_DIAG_SYSTEM);
    assert(ev(0x90,49,127,9135)==-1 && tap(12,9136)==EXPORT_TEXT);
    assert(ev(0x80,49,0,9138)==-1);
    assert(tap(7,9140)==-1 && ev(0x99,37,96,9150)==-1 && ev(0x89,37,0,9160)==-1);
    assert(tap(81,9170)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    assert(tap(54,9180)==-1 && tap(82,9190)==-1 && view.overlay==OVERLAY_DIAG_PADS);
    assert(ev(0x99,37,32,9200)==-1);
    assert(ev(0x99,37,99,9210)==-1); /* suppressed duplicate Note On */
    assert(view.diag_pads.pad[0].hits==1 && view.diag_pads.pad[0].velocity==32);
    assert(ev(0x89,37,0,9220)==-1 && ev(0x99,37,93,9280)==-1);
    assert(view.diag_pads.pad[0].hits==2 && view.diag_pads.pad[0].rapid==1);
    assert(view.diag_pads.rapid_total==1 && view.diag_pads.last==1 && view.pad_down[0]);
    assert(ev(0x99,37,0,9290)==-1 && !view.pad_down[0]);
    assert(ev(0x99,37,70,9361)==-1 && ev(0x89,37,0,9362)==-1);
    assert(view.diag_pads.pad[0].hits==3 && view.diag_pads.pad[0].rapid==1);
    assert(tap(12,9370)==-1 && !view.diag_pads.pad[0].hits && !view.diag_pads.rapid_total);
    assert(tap(81,9380)==-1 && tap(81,9390)==-1 && view.overlay==OVERLAY_NONE);
    assert(tap(6,9400)==-1 && view.command_open); /* SAMPLE still works unshifted */
    assert(ev(0x90,49,127,9500)==-1 && tap(6,9501)==-1);
    assert(ev(0x80,49,0,9502)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    view.diag_select=CHECK_KEYS;
    assert(tap(111,9503)==-1 && view.overlay==OVERLAY_CHECK_KEYS);
    assert(ev(0x90,6,127,9505)==-1 && view.check_panel.keys[0] && view.check_panel.held[0]);
    assert(ev(0x90,6,0,9506)==-1 && view.check_panel.keys[0] && !view.check_panel.held[0]);
    assert(ev(0xb0,100,1,9507)==-1 && view.check_panel.data_position==1);
    assert(ev(0xb0,100,127,9508)==-1 && view.check_panel.data_position==0);
    assert(ev(0xb0,20,127,9509)==-1 && view.check_panel.values[5]==127);
    assert(tap(81,9510)==-1 && view.overlay==OVERLAY_CHECK_KEYS);
    assert(ev(0x90,49,127,9511)==-1 && tap(13,9512)==EXPORT_SCREEN);
    assert(tap(6,9513)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    assert(ev(0x80,49,0,9514)==-1);
    view.diag_select=CHECK_LCD;
    assert(tap(111,9515)==-1 && view.overlay==OVERLAY_CHECK_LCD && !view.lcd_help_off);
    assert(tap(12,9516)==-1 && view.lcd_help_off);
    assert(tap(82,9517)==-1 && view.check_lcd==1 && view.lcd_help_off);
    assert(tap(12,9518)==-1 && !view.lcd_help_off);
    assert(tap(81,9519)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    view.diag_select=CHECK_NET;
    assert(tap(111,9520)==-1 && view.overlay==OVERLAY_CHECK_NET);
    assert(tap(82,9521)==-1);
    for(unsigned n=0;n<NET_PROBES;n++)assert(tap(12,9530+2*n)==-1);
    assert(view.net_page==NET_PROBES && tap(13,9550)==-1 && view.net_probe==NET_TRACE_GATEWAY);
    assert(tap(82,9552)==CHECK_NET_START && tap(14,9554)==CHECK_NET_STOP);
    assert(ev(0x90,49,127,9555)==-1 && tap(13,9556)==EXPORT_SCREEN);
    assert(tap(12,9557)==EXPORT_TEXT && view.net_page==NET_PROBES);
    assert(ev(0x80,49,0,9557)==-1 && tap(81,9558)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    assert(tap(14,9560)==-1);
    assert(ev(0x90,49,127,9561)==-1 && tap(14,9562)==EXPORT_ALL);
    assert(ev(0x80,49,0,9564)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    view.diag_select=CHECK_STORAGE;
    assert(tap(111,9566)==-1 && view.overlay==OVERLAY_CHECK_STORAGE);
    assert(tap(12,9568)==-1 && view.storage_page==1);
    assert(ev(0xb0,100,1,9570)==-1 && view.storage_page==0);
    assert(tap(81,9572)==-1 && view.overlay==OVERLAY_DIAG_MENU);
    view.diag_select=CHECK_AUDIO;
    assert(tap(111,9574)==-1 && view.overlay==OVERLAY_CHECK_AUDIO);
    assert(tap(12,9575)==CHECK_AUDIO_NEXT);
    assert(tap(82,9576)==CHECK_AUDIO_PLAY && tap(13,9578)==CHECK_AUDIO_MIC);
    assert(tap(81,9580)==CHECK_AUDIO_STOP && view.overlay==OVERLAY_DIAG_MENU);
    assert(!panel_rear_power(&view));
    assert(tap(81,9582)==-1 && view.overlay==OVERLAY_NONE);
    assert(panel_rear_power(&view) && view.overlay==OVERLAY_POWER && !view.power_select);
    assert(!panel_rear_power(&view) && tap(81,9584)==-1 && view.overlay==OVERLAY_NONE);
    assert(tap(14,9586)==-1 && view.overlay==OVERLAY_POWER);
    assert(tap(82,9588)==REQUEST_POWEROFF);
    assert(tap(81,9590)==-1 && view.overlay==OVERLAY_NONE);
    assert(tap(12,9592)==-1 && view.overlay==OVERLAY_HELP && view.help_page==0);
    assert(ev(0xb0,100,127,9593)==-1 && view.help_page==10);
    assert(tap(82,9594)==-1 && view.overlay==OVERLAY_HELP);
    assert(tap(81,9595)==-1 && view.overlay==OVERLAY_NONE);
    assert(tap(12,9596)==-1 && tap(12,9597)==-1 && view.overlay==OVERLAY_NONE);
    unsigned long long total=0,avail=0;
    diag_mem_line("MemTotal: 1048576 kB",&total,&avail);
    diag_mem_line("MemAvailable: 524288 kB",&total,&avail);
    diag_mem_line("MemFree: 1 kB",&total,&avail);
    assert(total==1048576 && avail==524288);
    puts("PASS: dedicated keys, Tab, ERASE, pad map and read-only Quick Diag");
}
