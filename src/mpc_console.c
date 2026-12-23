/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _GNU_SOURCE
#include "terminal.h"
#include "hw.h"
#include "font.h"
#include "surface.h"
#include "qa_keyboard.h"
#include "pad_keys.h"
#include <signal.h>
#include <poll.h>
#include <stdint.h>
#include <sys/wait.h>
#include <termios.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#define STBI_WRITE_NO_STDIO
#include "stb_image_write.h"
#include <sound/asound.h>
#include "pad_lights.h"

enum { LCD_W=320, LCD_H=240 };
static uint32_t paint_fb[LCD_W*LCD_H];
static volatile sig_atomic_t running=1;
static void stop(int s) { (void)s; running=0; }

static int open_control_surface(int direction) {
    FILE *f=fopen("/proc/asound/cards","r");
    char line[256], path[64];
    int card=-1, n;
    if (!f) return -1;
    while (fgets(line,sizeof line,f)) {
        if (strstr(line,"Control Surface") && sscanf(line,"%d",&n)==1) {
            card=n; break;
        }
    }
    fclose(f);
    if(card<0) { errno=ENODEV; return -1; }
    snprintf(path,sizeof path,"/dev/snd/midiC%dD0",card);
    int fd=open(path,(direction==SNDRV_RAWMIDI_STREAM_INPUT?O_RDONLY:O_WRONLY)|O_NONBLOCK|O_CLOEXEC);
    if(fd<0) return -1;
    struct snd_rawmidi_params prm={.stream=direction,
        .buffer_size=4096,.avail_min=1,.mode=SNDRV_RAWMIDI_MODE_FRAMING_NONE};
    if(ioctl(fd,SNDRV_RAWMIDI_IOCTL_PARAMS,&prm)<0) {int e=errno;close(fd);errno=e;return -1;}
    return fd;
}

static void glyph(int x,int y,unsigned char ch,uint32_t fg,uint32_t bg) {
    if(ch<32 || ch>126) ch='?';
    for(int r=0;r<FONT_S_H;r++)
        for(int c=0;c<FONT_S_W;c++)
            paint_fb[(y+r)*LCD_W+x+c]=(FONT_S[ch-32][r] & (0x80>>c)) ? fg : bg;
}
extern int hw_screen_failed;
#define SAMPLETERM_PUBLIC_VERSION "v0.2.0"
#define SAMPLETERM_VERSION SAMPLETERM_PUBLIC_VERSION ".1"
struct theme { const char *name; uint32_t bg, fg, cursor; };
static const struct theme themes[]={
    {"White on black",0x070c12,0xf2f5f7,0x55e6ef},
    {"Black on white",0xf4f2ee,0x101419,0x124b60},
    {"Amber CRT",0x190b03,0xffcb76,0xff9a41},
    {"Green phosphor",0x06130a,0x82f2a0,0xccffd5},
    {"Ice blue",0x081b36,0x9fe5ff,0xd4f4ff},
    {"Violet night",0x21102d,0xf1adff,0xffd0fa},
    {"Rose grid",0x2a1021,0xffb3d2,0xffe477},
    {"Solar sand",0x272117,0xffdfa2,0x82e4d7},
    {"Ocean LCD",0xd3ece4,0x0c463f,0x035a49}
};
static const char *const command_catalog[]={
    "alias",
    "cat",
    "cat /etc/os-release",
    "cat /proc/uptime",
    "cd",
    "cd -",
    "cd ~",
    "clear",
    "command -v",
    "date",
    "df -h",
    "df -h /boot",
    "dmesg",
    "du -sh",
    "echo",
    "env",
    "export",
    "free -m",
    "grep",
    "head",
    "help",
    "history",
    "id",
    "ip addr",
    "ip link",
    "ip route",
    "ls -la",
    "lsblk",
    "mount",
    "printf",
    "ps",
    "pwd",
    "read",
    "readlink",
    "seq",
    "sort",
    "ss -lntu",
    "stat",
    "systemctl --no-pager list-units",
    "systemctl status mpc-terminal-ram",
    "tail",
    "test",
    "top",
    "type",
    "uname -a",
    "uname -r",
    "uptime",
    "vi",
    "wc -l",
    "whoami",
};
enum { COMMAND_COUNT=sizeof command_catalog/sizeof command_catalog[0] };
_Static_assert(COMMAND_COUNT==50, "Expected 50 SAMPLE presets");
enum { THEME_COUNT=sizeof themes/sizeof themes[0] };
static void text_at(int x,int y,const char *s,uint32_t fg,uint32_t bg) {
    for(;*s && x+FONT_S_W<=320;s++,x+=FONT_S_W) if(x>=0)glyph(x,y,*s,fg,bg);
}
static void centered(int y,const char *s,uint32_t fg,uint32_t bg) {
    text_at((320-(int)strlen(s)*FONT_S_W)/2,y,s,fg,bg);
}
static int disk(int x,int y,int cx,int cy,int r) {
    int dx=x-cx,dy=y-cy;
    return dx*dx+dy*dy<=r*r;
}
#include "panel_input.h"
#include "check_linux.h"
#include "check_network.h"
#include "check_system.h"
static struct check_net network;
static uint64_t diag_next;
static char check_rows[6][48];
static int check_have_power,check_power_seen,check_power_grabbed,check_power_held;
static const char *check_mic_status="Not run";
static unsigned check_audio_last_input=CHECK_INPUT_COUNT;
static const char *const check_audio_inputs[CHECK_INPUT_COUNT]={"Built-in Mic","Rear Line L+R","Rear Line L","Rear Line R"};
static const char *check_audio_status="Ready; set a comfortable volume";
static const char *const check_lcd_names[]={"WHITE","BLACK","RED","GREEN","BLUE","GRAYSCALE"};
static void fill(int x,int y,int w,int h,uint32_t color) {
    for(int r=y;r<y+h;r++) for(int c=x;c<x+w;c++)paint_fb[r*LCD_W+c]=color;
}
#include "help_v017.h"
static void wave_stroke(int x,int y,int x1,int y1,uint32_t c,int thick) {
    int dx=x1-x,dy=y1-y,n=abs(dx)>abs(dy)?abs(dx):abs(dy);
    if(!n){fill(x,y,thick,thick,c);return;}
    for(int i=0;i<=n;i++)fill(x+(dx*i)/n,y+(dy*i)/n,thick,thick,c);
}
static void wave_logo(int x,int y,uint32_t cyan) {
    static const int wave[][2]={{27,25},{33,25},{38,17},{44,32},{50,13},{55,30},{60,22},{65,25},{70,25}};
    fill(x,y,78,43,0x07121e);
    fill(x,y,78,1,cyan);fill(x,y+42,78,1,cyan);
    fill(x,y,1,43,cyan);fill(x+77,y,1,43,cyan);
    fill(x+3,y+7,72,1,0x2a5068);
    fill(x+5,y+3,2,2,cyan);fill(x+10,y+3,2,2,0x2a5068);fill(x+15,y+3,2,2,0x2a5068);
    wave_stroke(x+8,y+19,x+15,y+25,cyan,2);
    wave_stroke(x+15,y+25,x+8,y+31,cyan,2);
    fill(x+19,y+32,7,2,cyan);
    for(unsigned i=1;i<sizeof wave/sizeof *wave;i++)
        wave_stroke(x+wave[i-1][0],y+wave[i-1][1],x+wave[i][0],y+wave[i][1],cyan,2);
}
static void wordmark(int y,uint32_t white,uint32_t cyan) {
    const char name[]="SampleTERM";
    const int x=(320-((int)sizeof name-1)*FONT_S_W*2)/2;
    for(unsigned i=0;i<sizeof name-1;i++)
        for(int r=0;r<FONT_S_H;r++)
            for(int c=0;c<FONT_S_W;c++)
                if(FONT_S[(unsigned char)name[i]-32][r] & (0x80>>c))
                    fill(x+(i*FONT_S_W+c)*2,y+r*2,2,2,i<6?white:cyan);
}
static void draw_pad_map(const struct viewport *v,int shift) {
    const uint32_t bg=0x0b1624, fg=0xd7e9f4, cell=0x162638, accent=0x55e6ef;
    fill(0,16,320,224,bg);
    char title[40];
    snprintf(title,sizeof title,"BANK %c / %s",'A'+(int)v->bank,shift?"SHIFT LAYER":"CHOOSE A CHARACTER");
    centered(29,title,accent,bg);
    for(unsigned i=0;i<16;i++) {
        const int x=28+(int)(i%4)*67, y=50+(3-(int)(i/4))*38;
        const int ch=pad_byte(v->bank,shift,0,i);
        char key[]={(char)ch,0}, num[4];
        snprintf(num,sizeof num,"%u",i+1);
        fill(x,y,62,34,cell);
        text_at(x+4,y+3,num,0x9bb7c8,cell);
        text_at(x+29,y+14,key,fg,cell);
    }
    centered(212,"PAD: Insert  /  STOP: Cancel",accent,bg);
}
static const char *diag_title(enum overlay overlay) {
    static const char *const titles[]={"SAMPLECHECK","SYSTEM INFO","PAD TEST","KEYS / KNOB TEST","LCD TEST","AUDIO TEST",
                                      "NETWORK DIAGNOSTICS","STORAGE INFO","USB INFO"};
    return titles[(unsigned)(overlay-OVERLAY_DIAG_MENU)];
}
static void draw_diag(const struct viewport *v) {
    const uint32_t bg=0x0b1624, fg=0xd7e9f4, cell=0x162638, accent=0x55e6ef, amber=0xffce70;
    fill(0,16,320,224,bg);
    const char *title=v->overlay==OVERLAY_CHECK_STORAGE?(v->storage_page?"STORAGE INFO / microSD":"STORAGE INFO / INTERNAL"):diag_title(v->overlay);
    if(v->overlay==OVERLAY_CHECK_LCD) {
        static const uint32_t colors[]={0xffffff,0x000000,0xff0000,0x00ff00,0x0000ff};
        if(v->check_lcd<5)fill(0,0,320,240,colors[v->check_lcd]);
        else for(int x=0;x<320;x++)fill(x,0,1,240,(uint32_t)(x*255/319)*0x010101u);
        if(!v->lcd_help_off) {
            const uint32_t panel=v->check_lcd<5?colors[v->check_lcd]:0x808080;
            const uint32_t ink=(v->check_lcd==1 || v->check_lcd==4)?0xffffff:0x000000;
            centered(8,check_lcd_names[v->check_lcd],ink,panel);
            centered(198,"DATA / PLAY: Next   STOP: Back",ink,panel);
            centered(214,"B1: Hide help   SHIFT+B2: Screenshot",ink,panel);
        }
        return;
    }
    centered(29,title,accent,bg);
    if(v->overlay==OVERLAY_DIAG_MENU) {
        for(unsigned i=0;i<CHECK_COUNT;i++) {
            const int y=50+(int)i*18;
            const uint32_t color=i==v->diag_select?0x23485c:cell;
            fill(12,y,296,16,color);
            text_at(20,y+2,diag_title(OVERLAY_DIAG_SYSTEM+(int)i),i==v->diag_select?accent:fg,color);
        }
        centered(198,"SHIFT+B3: Dump all diagnostics (.txt)",amber,bg);
        centered(219,"DATA: Select / PLAY: Open / STOP: Back",accent,bg);
        return;
    }
    if(v->overlay==OVERLAY_CHECK_KEYS) {
        const struct check_panel *p=&v->check_panel;
        for(unsigned i=0;i<CHECK_KEY_COUNT;i++) {
            const int x=12+(int)(i%3)*101,y=44+(int)(i/3)*13;
            text_at(x,y,check_keys[i].label,p->held[i]?0xff5159:p->keys[i]?0x75b8ff:fg,bg);
        }
        static const char *const labels[]={"DATA","K1","K2","K3","MAIN","FADER"};
        static const unsigned order[]={5,4,1,2,3,0};
        for(unsigned col=0;col<CHECK_KNOB_COUNT;col++) {
            const unsigned i=order[col];
            const int x=32+(int)col*51,y=164;
            const uint32_t color=p->knobs[i]?0x75b8ff:0x9bb7c8;
            if(i==5) {
                fill(x-1,y-12,3,25,0x405a70);
                fill(x-8,y+10-(int)p->values[i]*20/127,17,5,color);
            } else {
                for(int yy=y-12;yy<=y+12;yy++)for(int xx=x-12;xx<=x+12;xx++)
                    if(disk(xx,yy,x,y,12))paint_fb[yy*LCD_W+xx]=
                        disk(xx,yy,x,y,10)?0x172b3c:color;
                const double angle=i==0?p->data_position*6.283185307/128.0:
                    -2.35619449+p->values[i]*4.71238898/127.0;
                if(i==0) {
                    for(int notch=0;notch<8;notch++) {
                        const double a=angle+notch*0.7853981634;
                        const int x0=x+(int)round(8*sin(a)),y0=y-(int)round(8*cos(a));
                        const int x1=x+(int)round(12*sin(a)),y1=y-(int)round(12*cos(a));
                        wave_stroke(x0,y0,x1,y1,notch==0?color:0x09131f,notch==0?2:1);
                    }
                } else wave_stroke(x,y,x+(int)round(8*sin(angle)),y-(int)round(8*cos(angle)),color,2);
            }
            text_at(x-(int)strlen(labels[i])*FONT_S_W/2,179,labels[i],color,bg);
        }
        char line[48];
        if(p->value<128 && p->last)snprintf(line,sizeof line,"LAST: %s = %u",p->last,p->value);
        else snprintf(line,sizeof line,"LAST: %s",p->last?p->last:"--");
        text_at(12,194,line,fg,bg);
        text_at(12,208,check_power_seen?"REAR POWER: event seen":
            check_power_grabbed?"REAR POWER: tap to test; no action":check_have_power?"REAR POWER: passive; may shut down":"REAR POWER: no exposed key event",check_power_held?0xff5159:check_power_seen?0x75b8ff:amber,bg);
        centered(225,"SHIFT+SAMPLE: Back / SHIFT+B1/B2: Save",accent,bg);
        return;
    }
    if(v->overlay==OVERLAY_CHECK_AUDIO) {
        text_at(14,53,"PLAY: LEFT, then RIGHT test tone",fg,bg);
        text_at(14,70,check_audio_status,accent,bg);
        char source[45];
        snprintf(source,sizeof source,"B1: Source  <%s>",check_audio_inputs[v->audio_input]);
        text_at(14,94,source,fg,bg);
        text_at(14,112,"B2: Record 2 sec / replay from RAM",fg,bg);
        text_at(14,132,check_mic_status,accent,bg);
        text_at(14,166,"Use headphones. Output level is fixed.",fg,bg);
        text_at(14,186,"Rear Line only: adjust REC GAIN on MPC",fg,bg);
        centered(215,"STOP: Silence and back",accent,bg);
        return;
    }
    if(v->overlay==OVERLAY_CHECK_NET) {
        for(unsigned i=0;i<6;i++)text_at(8,52+(int)i*21,check_rows[i],i?fg:amber,bg);
        if(v->net_page==NET_PROBES)centered(183,"B2: Choose Test / PLAY: Run / B3: Cancel",accent,bg);
        centered(204,"B1: Next page / DATA: Scroll",accent,bg);
        centered(220,"STOP: Back / SHIFT+B1/B2: Save",accent,bg);
        return;
    }
    if(v->overlay>=OVERLAY_CHECK_NET) {
        for(unsigned i=0;i<6;i++)if(check_rows[i][0])
            text_at(18,56+(int)i*22,check_rows[i],fg,bg);
        if(v->overlay==OVERLAY_CHECK_STORAGE)centered(195,"B1 / DATA: Internal or microSD",accent,bg);
        centered(215,"STOP: Back",accent,bg);
        return;
    }
    if(v->overlay==OVERLAY_DIAG_SYSTEM) {
        for(unsigned i=0;i<6;i++)text_at(18,53+(int)i*23,check_rows[i],i?fg:amber,bg);
        centered(218,"STOP: Back / SHIFT+B1/B2: Save",accent,bg);
        return;
    }
    for(unsigned i=0;i<16;i++) {
        const struct diag_pad *p=&v->diag_pads.pad[i];
        const int x=13+(int)(i%4)*74, y=50+(3-(int)(i/4))*35;
        const uint32_t color=v->pad_down[i]?0x28594c:cell;
        char line[24];
        fill(x,y,70,31,color);
        snprintf(line,sizeof line,"PAD %02u%s",i+1,p->rapid?" *":"");
        text_at(x+4,y+2,line,p->rapid?amber:accent,color);
        snprintf(line,sizeof line,"V%03u x%04u",p->velocity,p->hits);
        text_at(x+4,y+17,line,fg,color);
    }
    char summary[48];
    snprintf(summary,sizeof summary,"Last: %02u   Rapid <=80 ms: %u",v->diag_pads.last,v->diag_pads.rapid_total);
    centered(195,summary,fg,bg);
    centered(215,"B1: Reset  /  STOP: Back",accent,bg);
}
static void draw_overlay(const struct viewport *v,int shift) {
    if(v->overlay==OVERLAY_NONE)return;
    if(v->overlay==OVERLAY_HELP){draw_help(v);return;}
    if(v->overlay==OVERLAY_PAD_MAP){draw_pad_map(v,shift);return;}
    if(v->overlay>=OVERLAY_DIAG_MENU){draw_diag(v);return;}
    const uint32_t bg=0x11233d, fg=0xd7e9f4, fine=0x9bb7c8, cyan=0x55e6ef;
    for(int y=54;y<196;y++) for(int x=24;x<296;x++)
        paint_fb[y*LCD_W+x]=(x==24||x==295||y==54||y==195)?cyan:bg;
    if(v->overlay==OVERLAY_ABOUT) {
        text_at(31,58,"ABOUT / OSCILLUNE",fine,bg);
        wave_logo(121,75,cyan);
        wordmark(120,0xe8f2f7,cyan);
        centered(146,SAMPLETERM_VERSION " / SAMPLECHECK",fg,bg);
        centered(162,"https://github.com/OSCILLUNE/SampleTERM",cyan,bg);
        centered(180,"B2 / STOP: Back",fine,bg);
        return;
    }
    if(v->overlay==OVERLAY_EGG) {
        centered(66,"GATOR SYSTEM CHECK",cyan,bg);
        fill(123,97,48,22,0x43ca85);
        fill(144,103,54,10,0x53e38e);
        fill(127,90,8,11,0x43ca85);
        fill(146,90,8,11,0x43ca85);
        fill(129,91,5,6,0xeaf0e0);
        fill(148,91,5,6,0xeaf0e0);
        fill(133,93,2,4,0x07121e);
        fill(152,93,2,4,0x07121e);
        for(int i=0;i<5;i++)fill(165+i*6,110,3,4,0xeaf0e0);
        centered(123,"The alligator ate your bug report.",fg,bg);
        centered(136,"Status: delicious.",0xffce70,bg);
        centered(150,"Download ArpeggiGator:",fine,bg);
        centered(163,"https://github.com/OSCILLUNE/ArpeggiGator",cyan,bg);
        centered(180,"B3 / STOP: Back",fine,bg);
        return;
    }
    for(int y=65;y<105;y++) for(int x=135;x<188;x++) {
        if(disk(x,y,169,80,13) && !disk(x,y,174,75,11))
            paint_fb[y*LCD_W+x]=0xf1d88a;
        if(disk(x,y,151,92,9)||disk(x,y,160,91,11)||disk(x,y,172,95,7)||(x>=150&&x<=172&&y>=92&&y<=102))
            paint_fb[y*LCD_W+x]=fine;
    }
    if(v->overlay==OVERLAY_STOPPING){centered(113,"Powering off...",fg,bg);return;}
    if(v->overlay==OVERLAY_POWER_ERROR) {
        centered(113,"Could not power off",fg,bg);
        centered(160,"STOP: Back     B3: Retry",fine,bg);
        return;
    }
    centered(113,"Power off the MPC?",fg,bg);
    centered(131,v->power_select?"  CANCEL    [POWER OFF]":"[CANCEL]      POWER OFF",cyan,bg);
    centered(154,"STOP: Cancel   PLAY: Power off",fg,bg);
    centered(174,"DATA: Select / Confirm",fine,bg);
}
static void glyph_compact(int x,int y,unsigned char ch,uint32_t fg,uint32_t bg) {
    static const unsigned rows[8]={2,3,4,5,6,7,9,10};
    if(ch<32 || ch>126) ch='?';
    for(int r=0;r<8;r++)
        for(int c=0;c<FONT_S_W;c++)
            paint_fb[(y+r)*LCD_W+x+c]=(FONT_S[ch-32][rows[r]] & (0x80>>c)) ? fg : bg;
}
static const unsigned hud_rows[8]={2,3,4,5,6,7,9,10};
static int hud(int x,const char *s,uint32_t fg) {
    /* Negative x measures the width without touching the framebuffer. */
    const int paint=x>=0;
    if(!paint)x=0;
    for(;*s;s++) {
        unsigned char ch=(unsigned char)*s;
        if(ch==' '){x+=3;continue;}
        const unsigned char *bits=FONT_S[(ch>=32 && ch<=126?ch:'?')-32];
        int left=6,right=-1;
        for(int i=0;i<6;i++) for(int y=0;y<12;y++)
            if(bits[y]&(0x80>>i)){if(i<left)left=i;if(i>right)right=i;}
        for(int y=0;y<8;y++) for(int i=left;i<=right && x+i-left<320;i++)
            if(paint && (bits[hud_rows[y]]&(0x80>>i)))paint_fb[(3+y)*LCD_W+x+i-left]=fg;
        x+=right>=left?right-left+2:3;
    }
    return x;
}
static void glyph_tiny(int x,int y,unsigned char ch,uint32_t fg) {
    static const unsigned rows[7]={2,3,5,6,8,9,10};
    static const unsigned masks[4]={0xc0,0x20,0x10,0x0c};
    if(ch<32 || ch>126) ch='?';
    for(int r=0;r<7;r++)
        for(int c=0;c<4;c++)
            if(FONT_S[ch-32][rows[r]]&masks[c])paint_fb[(y+r)*LCD_W+x+c]=fg;
}
static void draw_command_bar(const struct viewport *v,int cursor_y,int pitch) {
    const uint32_t bg=0x102838, bright=0xdef4f0, accent=0x7be6bc, dim=0x9ebbd0;
    int y=210;
    if(cursor_y>=0 && cursor_y<y+24 && cursor_y+pitch>y)y=18;
    fill(4,y,312,24,bg);
    fill(4,y,312,1,accent);
    fill(4,y+1,2,23,accent);
    text_at(10,y+6,"SAMPLE",accent,bg);
    fill(50,y+5,1,14,0x456473);
    text_at(57,y+6,command_catalog[v->command_index],bright,bg);
    char counter[8];
    snprintf(counter,sizeof counter,"%02u/%02u",v->command_index+1,(unsigned)COMMAND_COUNT);
    text_at(280,y+6,counter,dim,bg);
}
/* Render the CRT startup in-place. No asset decoding, disk I/O, or delay of input. */
static void draw_splash(unsigned ms) {
    if(ms>=2000)return;
    for(int y=0;y<LCD_H;y++)for(int x=0;x<LCD_W;x++) {
        const int dx=abs(x-160),dy=abs(y-120);
        uint32_t px=0x020608;
        if(ms<520) {
            unsigned w=ms<180?2:2+(ms-180)*158/340;
            if(dx<=(int)w && dy<=(ms<180?1:2))
                px=dy==0?0xcfffe9:0x328c69;
        } else {
            const int limit=2+(int)((ms-520)*118/500);
            if(dy<=limit) {
                if(ms<1030)px=(y%3==0)?0x093122:0x102f23;
                else {
                    int reveal=18+(int)((ms-1030)*222/860);
                    if(y<reveal) {
                        px=paint_fb[y*LCD_W+x];
                        if(y%3==0 && ms<1780)px=((px&0xfefefe)>>1)+((px&0xfcfcfc)>>2);
                    } else px=(y%3==0)?0x071410:0x0b2018;
                }
            }
        }
        paint_fb[y*LCD_W+x]=px;
    }
    if(ms>=1320 && ms<1870 && ((ms-1320)/110)%2==0) {
        const char tag[]="SampleTERM";
        const int right=312-(int)(sizeof tag-1)*FONT_S_W;
        for(unsigned i=0;i<sizeof tag-1;i++)
            for(int y=0;y<FONT_S_H;y++)for(int x=0;x<FONT_S_W;x++)
                if(FONT_S[(unsigned char)tag[i]-32][y]&(0x80>>x))
                    paint_fb[(220+y)*LCD_W+right+i*FONT_S_W+x]=0x82f2a0;
    }
}
static void draw(struct term *t,const struct viewport *v) {
    const struct theme *th=&themes[v->theme];
    const uint32_t fg=th->fg, muted=0x9ebbd0, cyan=0x55e6ef;
    for(int y=0;y<240;y++) for(int x=0;x<320;x++)
        paint_fb[y*LCD_W+x]=y<16 ? 0x11233d : th->bg;
    const char *sd=v->sd_badge==SD_BADGE_RW?"RW":v->sd_badge==SD_BADGE_RO?"RO":"--";
    const uint32_t sd_color=v->sd_badge==SD_BADGE_RW?0x82f2a0:v->sd_badge==SD_BADGE_RO?0xffce70:muted;
    int hx=hud(4,"SD:",muted);
    hx=hud(hx,sd,sd_color);
    hx=hud(hx," B1=HELP B2=INFO B3=OFF",muted);
    const char picker_label[]="DATA: LETTER=";
    const int picker_x=308-hud(-1,picker_label,muted);
    const uint32_t inactive=0x8b9098, active=0xff5159;
    const int ctrl_w=hud(-1,"CTRL",inactive), shift_w=hud(-1,"SHIFT",inactive);
    const int free_w=picker_x-hx-ctrl_w-shift_w;
    /* Split the three gutters evenly; at most one pixel of rounding. */
    if(free_w>=0) {
        const int ctrl_x=hx+free_w/3;
        const int shift_x=hx+ctrl_w+(free_w*2)/3;
        hud(ctrl_x,"CTRL",v->ctrl?active:inactive);
        hud(shift_x,"SHIFT",t->shift?active:inactive);
    }
    hud(picker_x,picker_label,muted);
    for(int y=1;y<13;y++)for(int x=309;x<319;x++)paint_fb[y*LCD_W+x]=cyan;
    glyph(311,1,term_candidate(t),0x07121e,cyan);

    int pitch=v->font_size==2?8:v->font_size==1?9:FONT_S_H;
    int char_w=v->font_size==2?5:FONT_S_W;
    int rows=(240-18)/pitch;
    int first=term_view_first(t,rows,v->fader<=2?0:v->fader);
    for(int y=0;y<rows;y++) {
        const char *line=term_line(t,first+y);
        if(!line) break;
        for(int x=0;x<TERM_COLS;x++) {
            int ax=4+x*char_w, ay=18+y*pitch;
            if(v->font_size==2) glyph_tiny(ax,ay,line[x],fg);
            else if(v->font_size==1) glyph_compact(ax,ay,line[x],fg,th->bg);
            else glyph(ax,ay,line[x],fg,th->bg);
        }
    }
    int cursor=(int)t->history_count+t->row-first;
    if(v->fader<=2 && t->cursor && cursor>=0 && cursor<rows && t->col>=0 && t->col<TERM_COLS)
        for(int x=0;x<char_w-1;x++) paint_fb[(18+cursor*pitch+pitch-1)*LCD_W+4+t->col*char_w+x]=th->cursor;
    draw_overlay(v,t->shift);
    if(v->command_open && v->overlay==OVERLAY_NONE) {
        int screen_y=(v->fader<=2 && cursor>=0 && cursor<rows)?18+cursor*pitch:-1;
        draw_command_bar(v,screen_y,pitch);
    }
    if(v->toast && !(v->overlay==OVERLAY_CHECK_LCD && v->lcd_help_off)) {
        fill(7,210,306,25,0x16394a);
        centered(217,v->toast,0xbdf5fc,0x16394a);
    }
    if(v->splash_ms)draw_splash(v->splash_ms);
    static uint32_t last[240][320];
    static int initial=1;
    int x0=320,y0=240,x1=0,y1=0;
    for(int y=0;y<240;y++) for(int x=0;x<320;x++) {
        uint32_t px=paint_fb[y*LCD_W+x];
        if(initial || px!=last[y][x]) {
            if(x<x0)x0=x;
            if(y<y0)y0=y;
            if(x>=x1)x1=x+1;
            if(y>=y1)y1=y+1;
            last[y][x]=px;
            hw_fb[y*hw_stride+x]=px;
        }
    }
    initial=0;
    hw_screen_flush(x0,y0,x1,y1);
    if(hw_screen_failed) running=0;
}
static int request_poweroff(void) {
    pid_t p=fork();
    if(p<0)return -1;
    if(p==0) {
        execl("/bin/systemctl","systemctl","--no-block","poweroff",(char *)NULL);
        execl("/usr/bin/systemctl","systemctl","--no-block","poweroff",(char *)NULL);
        _exit(127);
    }
    int status;
    pid_t r;
    do r=waitpid(p,&status,0); while(r<0 && errno==EINTR && running);
    return r==p && WIFEXITED(status) && WEXITSTATUS(status)==0 ? 0 : -1;
}
static int valid_catalog_text(const char *entry,size_t length) {
    return length>0 && length<=35 &&
        strspn(entry,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -/~")==length;
}
static void send_pty(int fd,const void *p,size_t n) {
    const unsigned char *b=p;
    while(n) {
        ssize_t sent=write(fd,b,n);
        if(sent<0 && errno==EINTR) continue;
        if(sent<=0) break;
        b+=(size_t)sent;n-=(size_t)sent;
    }
}
static void cursor_pty(int fd,int action) {
    struct termios a;
    if(tcgetattr(fd,&a)==0 && (a.c_lflag&ICANON)) return;
    static const char directions[]="DCAB";
    const char seq[]={27,'[',directions[action-CURSOR_LEFT]};
    send_pty(fd,seq,sizeof seq);
}
static int terminal_open_root_shell(pid_t *child) {
    if(getuid()!=0 || geteuid()!=0) {errno=EPERM;return -1;}
    struct winsize sz={.ws_row=TERM_ROWS,.ws_col=TERM_COLS,.ws_xpixel=312,.ws_ypixel=216};
    int master;
    pid_t p=forkpty(&master,NULL,NULL,&sz);
    if(p<0)return -1;
    if(p==0) {
        struct termios a;
        if(tcgetattr(0,&a)==0){a.c_cc[VERASE]=127;(void)tcsetattr(0,TCSANOW,&a);}
        execl("/run/mpc-terminal-ram/bash-launch","bash-launch",(char *)NULL);
        _exit(127);
    }
    int flags=fcntl(master,F_GETFD);
    if(flags>=0)(void)fcntl(master,F_SETFD,flags|FD_CLOEXEC);
    *child=p;
    return master;
}

/* Keep all writes anchored to the SD card's verified root directory. */
static int subdir(int parent,const char *name,dev_t dev) {
    if(mkdirat(parent,name,0700)<0 && errno!=EEXIST)return -1;
    int fd=openat(parent,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(fd<0)return -1;
    struct stat now;
    if(fstat(fd,&now)<0 || now.st_dev!=dev){close(fd);errno=ENODEV;return -1;}
    return fd;
}
static int export_dir(const char *card,const struct stat *original,int jpg) {
    if(!card || !*card){errno=ENODEV;return -1;}
    int root=open(card,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(root<0)return -1;
    struct stat now;
    if(fstat(root,&now)<0 || now.st_dev!=original->st_dev || now.st_ino!=original->st_ino) {
        close(root);errno=ENODEV;return -1;
    }
    int base=subdir(root,"SampleTERM",original->st_dev);
    close(root);
    if(base<0)return -1;
    int dir=subdir(base,jpg?"screen":"log",original->st_dev);
    close(base);
    return dir;
}
struct jpg_output {FILE *f;int failed;};
static void jpg_chunk(void *ctx,void *data,int size) {
    struct jpg_output *out=ctx;
    if(size<0 || (!out->failed && fwrite(data,1,(size_t)size,out->f)!=(size_t)size))out->failed=1;
}
static int write_jpg(FILE *f) {
    static unsigned char pixels[LCD_W*LCD_H*3];
    for(size_t i=0;i<LCD_W*LCD_H;i++) {
        const uint32_t px=paint_fb[i];
        pixels[3*i]=(unsigned char)(px>>16);
        pixels[3*i+1]=(unsigned char)(px>>8);
        pixels[3*i+2]=(unsigned char)px;
    }
    struct jpg_output out={.f=f};
    return stbi_write_jpg_to_func(jpg_chunk,&out,LCD_W,LCD_H,3,pixels,95) && !out.failed ? 0 : -1;
}
static int write_text(FILE *f,const struct term *t) {
    int last=(int)t->history_count+t->row;
    for(int y=(int)t->history_count+TERM_ROWS-1;y>last;y--) {
        const char *line=term_line(t,y);
        for(int x=0;x<TERM_COLS;x++) if(line[x]!=' '){last=y;break;}
    }
    for(int y=0;y<=last;y++) {
        const char *line=term_line(t,y);
        size_t n=TERM_COLS;
        while(n && line[n-1]==' ')n--;
        if(fwrite(line,1,n,f)!=n || fputc('\n',f)==EOF)return -1;
    }
    return 0;
}
static const char *verified_card(const char *card,const struct stat *original) {
    struct stat fresh;
    return card && lstat(card,&fresh)==0 && S_ISDIR(fresh.st_mode) &&
        fresh.st_dev==original->st_dev && fresh.st_ino==original->st_ino ? card : NULL;
}
static enum sd_badge read_sd_badge(const char *card,const struct stat *original) {
    const char *path=verified_card(card,original);
    struct statvfs sv;
    if(!path || statvfs(path,&sv)<0)return SD_BADGE_NONE;
    return sv.f_flag&ST_RDONLY?SD_BADGE_RO:SD_BADGE_RW;
}
static void report_line(FILE *f,const char *s) {
    for(const unsigned char *p=(const unsigned char *)s;*p;p++)
        fputc(*p==9?' ':*p>=32 && *p<127?*p:'?',f);
    fputc('\n',f);
}
static void report_rows(FILE *f,char rows[6][48]) {
    for(unsigned i=0;i<6;i++)if(rows[i][0])report_line(f,rows[i]);
}
static int write_diag_section(FILE *f,const struct viewport *v,const char *card,enum overlay section) {
    char rows[6][48]={{0}};
    switch(section) {
    case OVERLAY_DIAG_MENU:
        fprintf(f,"Selected: %s\n",diag_title(OVERLAY_DIAG_SYSTEM+(int)v->diag_select));
        for(unsigned i=0;i<CHECK_COUNT;i++)report_line(f,diag_title(OVERLAY_DIAG_SYSTEM+(int)i));
        break;
    case OVERLAY_DIAG_SYSTEM:
        check_system(0,card,rows);report_rows(f,rows);
        break;
    case OVERLAY_DIAG_PADS:
        fprintf(f,"Rapid re-strikes (<=80ms): %u\n",v->diag_pads.rapid_total);
        for(unsigned i=0;i<16;i++){
            const struct diag_pad *p=&v->diag_pads.pad[i];
            fprintf(f,"Pad %02u: hits %u, velocity %u, rapid %u, %s\n",i+1,p->hits,p->velocity,p->rapid,
                v->pad_down[i]?"held":"released");
        }
        break;
    case OVERLAY_CHECK_KEYS:
        for(unsigned i=0;i<CHECK_KEY_COUNT;i++)fprintf(f,"%s: %s\n",check_keys[i].label,
            v->check_panel.held[i]?"held":v->check_panel.keys[i]?"seen":"not seen");
        for(unsigned i=0;i<CHECK_KNOB_COUNT;i++){
            fprintf(f,"%s: %s",check_knobs[i].label,v->check_panel.knobs[i]?"seen":"not seen");
            if(v->check_panel.knobs[i])fprintf(f,", %s %u",i?"value":"MIDI delta byte",v->check_panel.values[i]);
            fputc('\n',f);
        }
        fprintf(f,"Rear POWER: %s\n",check_power_seen?"event seen":check_have_power?"not seen":"no exposed event");
        break;
    case OVERLAY_CHECK_LCD:
        fprintf(f,"Pattern: %s\nGuide: %s\nThis report does not inspect the panel.\n",
            check_lcd_names[v->check_lcd],v->lcd_help_off?"hidden":"visible");
        break;
    case OVERLAY_CHECK_AUDIO:
        report_line(f,check_audio_device_label());
        report_line(f,check_audio_status);
        if(check_audio_last_input<CHECK_INPUT_COUNT)
            fprintf(f,"Input test (%s): ",check_audio_inputs[check_audio_last_input]);
        else fprintf(f,"Input test: ");
        report_line(f,check_mic_status);
        report_line(f,"Audio samples are not included.");
        break;
    case OVERLAY_CHECK_NET:
        for(unsigned i=0;i<NET_PAGES;i++){
            struct net_text data;
            const char *title=check_net_collect(&network,i,v->net_probe,&data);
            fprintf(f,"[%s]\n",title);
            for(unsigned j=0;j<data.count;j++)report_line(f,data.lines[j]);
            fputc('\n',f);
        }
        break;
    case OVERLAY_CHECK_STORAGE:
        for(unsigned i=0;i<2;i++) {
            fprintf(f,"[%s]\n",i?"microSD":"Internal storage");
            check_storage(i,card,rows);report_rows(f,rows);fputc('\n',f);
        }
        break;
    case OVERLAY_CHECK_USB:check_usb(rows);report_rows(f,rows);break;
    default:return -1;
    }
    return ferror(f)?-1:0;
}
static int write_diag_report(FILE *f,const struct viewport *v,const char *card,const char *date,int all) {
    fprintf(f,"SampleTERM %s / SampleCHECK / %s\nUTC: %s\n\n",SAMPLETERM_PUBLIC_VERSION,
            all?"ALL DIAGNOSTICS":diag_title(v->overlay),date);
    if(!all)return write_diag_section(f,v,card,v->overlay);
    fprintf(f,"Read-only snapshot. No probes or recording were started.\n"
              "May contain local addresses and host names. Review before sharing.\n");
    for(unsigned i=0;i<CHECK_COUNT;i++) {
        const enum overlay section=OVERLAY_DIAG_SYSTEM+(int)i;
        fprintf(f,"\n== %s ==\n",diag_title(section));
        if(write_diag_section(f,v,card,section)<0)return -1;
    }
    fprintf(f,"\n== EXTRA SYSTEM DETAILS ==\nCPUs online: %ld\nPage size: %ld bytes\n",
            sysconf(_SC_NPROCESSORS_ONLN),sysconf(_SC_PAGESIZE));
    FILE *mem=fopen("/proc/meminfo","r");
    if(mem) {
        char line[128];
        while(fgets(line,sizeof line,mem)) {
            if(strncmp(line,"SwapTotal:",10) && strncmp(line,"SwapFree:",9) && strncmp(line,"Buffers:",8) &&
               strncmp(line,"Cached:",7) && strncmp(line,"Dirty:",6))continue;
            line[strcspn(line,"\r\n")]=0;report_line(f,line);
        }
        fclose(mem);
    }
    struct usb_udc u={0};usb_udc_scan("/sys",&u);
    fprintf(f,"USB peripheral controllers: %u\n",u.count);
    if(u.count) {
        fprintf(f,"UDC driver: "); report_line(f,u.driver[0]?u.driver:"not reported");
        const char *const fields[]={"maximum_speed","current_speed","state"};
        for(unsigned i=0;i<sizeof fields/sizeof *fields;i++) {
            char attr[48];
            if(usb_attr("/sys/class/udc",u.id,fields[i],attr,sizeof attr)) {
                fprintf(f,"UDC %s: ",fields[i]);report_line(f,attr);
            }
        }
        struct usb_functions fn={0};
        (void)usb_configfs("/sys",&u,&fn);
        for(unsigned i=0;i<fn.count;i++){fprintf(f,"Gadget function: ");report_line(f,fn.names[i]);}
    }
    return ferror(f)?-1:0;
}
static int export_save(const char *card,const struct stat *original,const struct term *t,
                       const struct viewport *v,int mode) {
    const int jpg=mode==EXPORT_SCREEN,all=mode==EXPORT_ALL;
    int dir=export_dir(card,original,jpg);
    if(dir<0)return -1;
    char date[24],name[80];
    time_t ts=time(NULL);
    struct tm utc;
    if(!gmtime_r(&ts,&utc)||!strftime(date,sizeof date,"%Y%m%d-%H%M%SZ",&utc))strcpy(date,"undated");
    const int report=!jpg && v->overlay>=OVERLAY_DIAG_MENU;
    int fd=-1;
    for(unsigned i=0;i<100;i++) {
        snprintf(name,sizeof name,"%s-%s-%02u.%s",jpg?"screen":all?"diagnostic-all":report?"diagnostic":"session",date,i,jpg?"jpg":"txt");
        fd=openat(dir,name,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if(fd>=0 || errno!=EEXIST)break;
    }
    if(fd<0){close(dir);return -1;}
    FILE *f=fdopen(fd,"wb");
    int ok=-1;
    if(f) {
        ok=jpg?write_jpg(f):report?write_diag_report(f,v,verified_card(card,original),date,all):write_text(f,t);
        if(fflush(f)!=0 || fsync(fd)!=0)ok=-1;
        if(fclose(f)!=0)ok=-1;
    } else close(fd);
    if(ok<0)(void)unlinkat(dir,name,0);
    close(dir);
    return ok;
}
static void show_toast(struct viewport *v,const char *s) {
    v->toast=s;
    if(clock_gettime(CLOCK_MONOTONIC,&v->toast_until)!=0){v->toast=NULL;return;}
    v->toast_until.tv_sec+=3;
}
static int expire_toast(struct viewport *v) {
    struct timespec now;
    if(!v->toast || clock_gettime(CLOCK_MONOTONIC,&now)!=0)return 0;
    if(now.tv_sec<v->toast_until.tv_sec ||
        (now.tv_sec==v->toast_until.tv_sec && now.tv_nsec<v->toast_until.tv_nsec))return 0;
    v->toast=NULL;
    return 1;
}
static uint64_t monotonic_ms(void) {
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return 0;
    return (uint64_t)t.tv_sec*1000+(uint64_t)t.tv_nsec/1000000;
}
int main(int argc,char **argv) {
    const char *card=argc==2?argv[1]:NULL;
    struct stat card_id={0},media_id={0};
    if(card && (strncmp(card,"/media/",7) || stat(card,&card_id)<0 ||
                stat("/media",&media_id)<0 || card_id.st_dev==media_id.st_dev))card=NULL;
    signal(SIGTERM,stop); signal(SIGINT,stop);
    int input=open_control_surface(SNDRV_RAWMIDI_STREAM_INPUT);
    if(input<0) {perror("Control Surface");return 1;}
    int kbd=keyboard_open();
    if(kbd<0) fprintf(stderr,"USB keyboard not found; panel controls still active\n");
    struct keyboard key_state={0};
    hw_screen_open();
    if(!hw_fb) {fputs("failed to open QA DRM scanout\n",stderr);return 1;}
    int light_fd=open_control_surface(SNDRV_RAWMIDI_STREAM_OUTPUT);
    struct pad_lights lights={0};
    struct viewport view={0};
    view.sd_badge=read_sd_badge(card,&card_id);
    uint64_t sd_badge_next=0;
    int power_fd=check_power_open(&check_power_grabbed);
    check_have_power=power_fd>=0;
    uint64_t power_down_at=0;
    int audio_mic=0,mic_phase=0;uint64_t audio_start=0;
    pid_t audio_pid=-1;
    uint64_t audio_deadline=0;
    enum overlay prior=OVERLAY_NONE;
    while(running) {
        struct term t; struct parser p={0}; unsigned char down[128]={0};
        term_init(&t);
        pid_t child=-1; int master=terminal_open_root_shell(&child);
        if(master<0) {perror("root shell PTY");break;}
        const uint64_t splash_start=monotonic_ms();
        int splashing=splash_start!=0;
        view.splash_ms=splashing?1:0;
        draw(&t,&view);
        unsigned scan=0;
        while(running) {
            if(kbd<0 && (++scan%5)==0) {kbd=keyboard_open();if(kbd>=0) memset(&key_state,0,sizeof key_state);}
            struct pollfd f[4]={{master,POLLIN,0},{input,POLLIN,0},{kbd,POLLIN,0},{power_fd,POLLIN,0}};
            pad_lights_set_bank(&lights,view.bank);
            pad_lights_tick(light_fd,&lights);
            const int animating=light_fd>=0&&(lights.mode!=LIGHT_OFF||lights.off<lights.count);
            int rc=poll(f,4,panel_timeout(&view,monotonic_ms(),animating?PAD_LIGHT_MS:splashing?50:200));
            if(rc<0 && errno==EINTR) continue;
            if(rc<0) break;
            if(waitpid(child,NULL,WNOHANG)==child) {child=-1;break;}
            if((f[0].revents & (POLLERR|POLLNVAL)) || (f[1].revents & (POLLHUP|POLLERR|POLLNVAL))) break;
            int repaint=expire_toast(&view);
            if(f[3].revents&POLLIN) {
                struct input_event ev[16];
                ssize_t n=read(power_fd,ev,sizeof ev);
                for(size_t i=0;n>0 && i<(size_t)n/sizeof *ev;i++) {
                    if(ev[i].type==EV_SYN && ev[i].code==SYN_DROPPED) {
                        power_down_at=0;check_power_held=0;continue;
                    }
                    if(ev[i].type!=EV_KEY || ev[i].code!=KEY_POWER || ev[i].value==2)continue;
                    if(ev[i].value==1) {
                        power_down_at=view.overlay==OVERLAY_NONE?monotonic_ms():0;
                        if(view.overlay==OVERLAY_CHECK_KEYS)check_power_seen=check_power_held=1;
                    } else {
                        check_power_held=0;
                        if(check_power_grabbed && power_down_at && monotonic_ms()-power_down_at<=1000 &&
                           panel_rear_power(&view)){splashing=0;view.splash_ms=0;view.toast=NULL;}
                        power_down_at=0;
                    }
                    repaint=1;
                }
            }
            if(f[3].revents&(POLLERR|POLLNVAL|POLLHUP)) {
                close(power_fd);power_fd=-1;check_have_power=check_power_grabbed=check_power_held=0;power_down_at=0;repaint=1;
            }
            if(f[0].revents&POLLIN) {
                unsigned char buf[4096]; ssize_t n=read(master,buf,sizeof buf);
                if(n>0){
                    const unsigned clear_serial=t.clear_serial;
                    term_feed(&t,buf,(size_t)n);
                    if(t.clear_serial!=clear_serial)view.fader=0;
                    repaint=1;
                }
                else if(n==0 || (errno!=EAGAIN && errno!=EINTR)) break;
            } else if(f[0].revents&POLLHUP) break;
            if(f[1].revents&POLLIN) {
                splashing=0;view.splash_ms=0;
                unsigned char buf[256]; ssize_t n=read(input,buf,sizeof buf);
                for(ssize_t i=0;i<n;i++) {
                    const enum overlay before=view.overlay;
                    int ch=accept_midi(&t,&p,buf[i],down,&view,monotonic_ms());
                    if(before!=view.overlay)view.toast=NULL;
                    if(ch==REQUEST_EXIT){running=0;break;}
                    if(ch==CHECK_NET_START){view.net_offset=0;check_net_start(&network,view.net_probe);}
                    if(ch==CHECK_NET_STOP)check_net_stop(&network);
                    if(ch==CHECK_AUDIO_NEXT && audio_pid<0) {
                        view.audio_input=(view.audio_input+1)%CHECK_INPUT_COUNT;
                    }
                    if((ch==CHECK_AUDIO_PLAY || ch==CHECK_AUDIO_MIC) && audio_pid<0) {
                        audio_mic=ch==CHECK_AUDIO_MIC;mic_phase=0;
                        audio_start=monotonic_ms();
                        if(audio_mic)check_audio_last_input=view.audio_input;
                        audio_pid=audio_mic?check_input_start((enum check_input_source)view.audio_input):check_audio_start();
                        audio_deadline=audio_start+(audio_mic?9000:4500);
                        if(audio_mic) {
                            check_mic_status=audio_pid>=0?"Recording ... feed a signal now":
                                errno==ENOTSUP?"Inputs unavailable in this emulator":
                                errno==EBUSY?"Audio input route is busy":
                                errno==ENODATA?"Analog input route unavailable":
                                "No verified onboard capture";
                        } else check_audio_status=audio_pid>=0?"Preparing output; wait for L / R...":
                            errno==ENODEV?"No onboard playback listed":
                            errno==EEXIST?"Multiple outputs; test skipped":"Could not start audio test";
                    }
                    if(ch==CHECK_AUDIO_STOP && audio_pid>0) {
                        kill(audio_pid,SIGKILL);
                        while(waitpid(audio_pid,NULL,0)<0 && errno==EINTR){}
                        audio_pid=-1;
                        if(audio_mic)check_mic_status=check_input_finish()<0?"Route not restored; return to stock":"Canceled";
                        else check_audio_status="Canceled";
                    }
                    if(ch==CYCLE_PAD_LIGHTS) {
                        lights.mode=(lights.mode+1)%LIGHT_COUNT;
                        lights.frame=0;
                        lights.next=0;
                        pad_lights_tick(light_fd,&lights);
                        if(!view.command_open)show_toast(&view,light_fd>=0?
                            pad_light_labels[lights.mode]:"Pad lights unavailable");
                    } else if(ch==CYCLE_LED_DIE) {
                        static const char *const led_palette[]={ "White LEDs: die B", "White LEDs: die A", "White LEDs: single-color only" };
                        lights.white_die=(lights.white_die+1u)%3u;
                        if(lights.mode!=LIGHT_OFF)lights.next=0;
                        if(!view.command_open)show_toast(&view,led_palette[lights.white_die]);
                    } else if(ch==INSERT_COMMAND) {
                        if(tcgetpgrp(master)==child) {
                            const char *entry=command_catalog[view.command_index];
                            const size_t length=strlen(entry);
                            if(valid_catalog_text(entry,length)) {
                                view.fader=0;
                                send_pty(master,entry,length);
                            } else show_toast(&view,"Invalid preset: nothing inserted");
                        } else {
                            show_toast(&view,"Return to Bash to insert a command");
                        }
                    } else if(ch==CYCLE_THEME) {
                        view.theme=(view.theme+1)%THEME_COUNT;
                        if(!view.command_open)show_toast(&view,themes[view.theme].name);
                    } else if(ch==EXPORT_TEXT || ch==EXPORT_SCREEN || ch==EXPORT_ALL) {
                        const int jpg=ch==EXPORT_SCREEN;
                        if(jpg){view.toast=NULL;draw(&t,&view);}
                        int ok=export_save(card,&card_id,&t,&view,ch);
                        show_toast(&view,ok<0?"Could not save to SD":
                            jpg?"LCD screenshot saved to SD":ch==EXPORT_ALL?"All diagnostics saved to SD":view.overlay>=OVERLAY_DIAG_MENU?
                            "Diagnostic report saved to SD":"Session text saved to SD");
                    } else if(ch==REQUEST_POWEROFF) {
                        view.overlay=OVERLAY_STOPPING;draw(&t,&view);
                        if(request_poweroff()<0)view.overlay=OVERLAY_POWER_ERROR;
                    } else if(ch>=CURSOR_LEFT && ch<=CURSOR_DOWN) cursor_pty(master,ch);
                    else if(ch>=0 && ch<256) {unsigned char b=(unsigned char)ch;send_pty(master,&b,1);}
                }
                repaint=1;
            }
            if(!running)break;
            if(panel_repeat(&view,monotonic_ms())>=0) {
                const unsigned char backspace=127;
                send_pty(master,&backspace,1);
            }
            if(f[2].revents&POLLIN) {
                splashing=0;view.splash_ms=0;repaint=1;
                struct input_event ev[32];
                ssize_t n=read(kbd,ev,sizeof ev);
                for(size_t i=0;n>0 && i<(size_t)n/sizeof *ev;i++) {
                    unsigned char seq[8];
                    size_t sz=keyboard_translate(&key_state,&ev[i],seq);
                    if(sz && view.overlay==OVERLAY_NONE) {
                        if(view.command_open && sz==1 && (seq[0]=='\r'||seq[0]=='\n'||seq[0]==27)) {
                            view.command_open=0;repaint=1;continue;
                        }
                        if(sz>=3 && seq[0]==27 && seq[1]=='[') {
                            struct termios a;
                            if(tcgetattr(master,&a)==0 && (a.c_lflag&ICANON)) continue;
                        }
                        send_pty(master,seq,sz);
                    }
                }
            }
            if(f[2].revents & (POLLERR|POLLNVAL|POLLHUP)) {close(kbd);kbd=-1;}
            const uint64_t now=monotonic_ms();
            if(now>=sd_badge_next) {
                const enum sd_badge current=read_sd_badge(card,&card_id);
                sd_badge_next=now+1000u;
                if(current!=view.sd_badge){view.sd_badge=current;repaint=1;}
            }
            if(splashing) {
                if(now-splash_start>=2000){splashing=0;view.splash_ms=0;}
                else view.splash_ms=(unsigned)(now-splash_start)+1;
                repaint=1;
            }
            if(view.overlay==OVERLAY_CHECK_NET) {
                if(check_net_poll(&network))repaint=1;
                if(repaint)diag_next=0;
            }
            if((view.overlay==OVERLAY_DIAG_SYSTEM || view.overlay==OVERLAY_CHECK_STORAGE) && repaint)diag_next=0;
            if(view.overlay!=prior) {
                if(prior==OVERLAY_CHECK_NET)check_net_stop(&network);
                if(view.overlay==OVERLAY_DIAG_SYSTEM || view.overlay>=OVERLAY_CHECK_NET)diag_next=0;
                prior=view.overlay;
                repaint=1;
            }
            if(audio_pid>0) {
                if(audio_mic && !mic_phase && now-audio_start>=2250) {
                    check_mic_status="Playing recording ... listen";mic_phase=1;repaint=1;
                }
                int status;pid_t done=waitpid(audio_pid,&status,WNOHANG);
                if(done==audio_pid || (done<0 && errno==ECHILD)) {
                    const int rc=done==audio_pid && WIFEXITED(status)?WEXITSTATUS(status):-1;
                    const char *result;
                    switch(rc) {
                    case 0:result=audio_mic?"Done. Did you hear the input?":"Done. Did you hear both channels?";break;
                    case CHECK_PCM_OPEN:result="Cannot open onboard audio";break;
                    case CHECK_PCM_PARAMS:result="ALSA rejected audio format";break;
                    case CHECK_PCM_BUSY:result="Audio device is busy";break;
                    case CHECK_MIC_ROUTE:result="Unable to switch analog input";break;
                    case CHECK_MIC_SILENT:result="No clear signal from selected input";break;
                    case CHECK_MIC_RESTORE:result="Input route restoration needed a retry";break;
                    default:result="Audio test failed while streaming";break;
                    }
                    if(audio_mic)check_mic_status=check_input_finish()<0?"Route not restored; return to stock":result;
                    else check_audio_status=result;
                    audio_pid=-1;repaint=1;
                } else if(view.overlay!=OVERLAY_CHECK_AUDIO || now>=audio_deadline) {
                    kill(audio_pid,SIGKILL);
                    while(waitpid(audio_pid,NULL,0)<0 && errno==EINTR){}
                    audio_pid=-1;
                    const char *result=view.overlay==OVERLAY_CHECK_AUDIO?"Audio test timed out":"Stopped";
                    if(audio_mic)check_mic_status=check_input_finish()<0?"Route not restored; return to stock":result;
                    else check_audio_status=result;
                    repaint=1;
                }
            }
            if(view.overlay==OVERLAY_DIAG_SYSTEM || view.overlay>=OVERLAY_CHECK_NET) {
                if(!diag_next || now>=diag_next) {
                    if(view.overlay==OVERLAY_DIAG_SYSTEM)check_system(0,NULL,check_rows);
                    else {
                        memset(check_rows,0,sizeof check_rows);
                        if(view.overlay==OVERLAY_CHECK_NET) {
                            unsigned limit=check_net_show(&network,view.net_page,view.net_offset,view.net_probe,check_rows);
                            if(view.net_offset>limit)view.net_offset=limit;
                        }
                        if(view.overlay==OVERLAY_CHECK_USB)check_usb(check_rows);
                        if(view.overlay==OVERLAY_CHECK_STORAGE)
                            check_storage(view.storage_page,verified_card(card,&card_id),check_rows);
                    }
                    diag_next=now+1000;
                    repaint=1;
                }
            } else diag_next=0;
            if(repaint) draw(&t,&view);
        }
        close(master);
        if(child>0) {kill(child,SIGHUP);while(waitpid(child,NULL,0)<0 && errno==EINTR){}}
        break; /* exit or Ctrl-D returns to stock, never autologs in again */
    }
    check_net_stop(&network);
    if(power_fd>=0)close(power_fd);
    if(audio_pid>0) {
        kill(audio_pid,SIGKILL);
        while(waitpid(audio_pid,NULL,0)<0 && errno==EINTR){}
    }
    if(check_input_finish()<0)fputs("Could not restore audio input route\n",stderr);
    pad_lights_off(light_fd,&lights);
    if(light_fd>=0)close(light_fd);
    close(input);
    if(kbd>=0) close(kbd);
    hw_screen_close();
    return 0;
}
