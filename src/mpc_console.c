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
#define SAMPLETERM_VERSION "v0.1.12"
enum overlay { OVERLAY_NONE, OVERLAY_HELP, OVERLAY_ABOUT, OVERLAY_POWER, OVERLAY_POWER_ERROR, OVERLAY_STOPPING, OVERLAY_EGG };
struct viewport {
    unsigned fader, bank, help_page, theme, command_index;
    int command_open;
    int font_size, ctrl, power_select;
    enum overlay overlay;
    const char *toast;
    struct timespec toast_until;
    unsigned char pad_down[16];
};
struct theme { const char *name; uint32_t bg, fg, cursor; };
static const struct theme themes[]={
    {"White on black",0x070c12,0xf2f5f7,0x55e6ef},
    {"Black on white",0xf4f2ee,0x101419,0x124b60},
    {"Amber CRT",0x190b03,0xffcb76,0xff9a41},
    {"Green phosphor",0x06130a,0x82f2a0,0xccffd5},
    {"Ice blue",0x081b36,0x9fe5ff,0xd4f4ff},
    {"Violet night",0x21102d,0xf1adff,0xffd0fa}
};
static const char *const command_catalog[]={
    "alias",
    "cat",
    "cd",
    "clear",
    "command -v",
    "date",
    "df -h",
    "dmesg",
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
    "ls -la",
    "printf",
    "ps",
    "pwd",
    "read",
    "seq",
    "sort",
    "stat",
    "systemctl --no-pager list-units",
    "systemctl status mpc-terminal-ram",
    "tail",
    "test",
    "top",
    "type",
    "uname -a",
    "uptime",
    "vi",
    "wc -l",
    "whoami",
};
enum { COMMAND_COUNT=sizeof command_catalog/sizeof command_catalog[0] };
enum { THEME_COUNT=sizeof themes/sizeof themes[0] };
static void text_at(int x,int y,const char *s,uint32_t fg,uint32_t bg) {
    for(;*s && x+FONT_S_W<=320;s++,x+=FONT_S_W) glyph(x,y,*s,fg,bg);
}
static void centered(int y,const char *s,uint32_t fg,uint32_t bg) {
    text_at((320-(int)strlen(s)*FONT_S_W)/2,y,s,fg,bg);
}
static int disk(int x,int y,int cx,int cy,int r) {
    int dx=x-cx,dy=y-cy;
    return dx*dx+dy*dy<=r*r;
}
#define HELP_PAGES 9
static void fill(int x,int y,int w,int h,uint32_t color) {
    for(int r=y;r<y+h;r++) for(int c=x;c<x+w;c++)paint_fb[r*LCD_W+c]=color;
}
static void help_step(struct viewport *v,int delta) {
    v->help_page=(unsigned)((int)v->help_page+HELP_PAGES+delta)%HELP_PAGES;
}
static void draw_help(const struct viewport *v) {
    const uint32_t bg=0x0b1624, title=0x14283b, line=0x162638;
    const uint32_t fg=0xd7e9f4, fine=0xaac2d7, cyan=0x55e6ef, amber=0xffce70;
    static const char *titles[HELP_PAGES]={
        "01  KEYS","02  INFO & SAFETY","03  DISPLAY & MODIFIERS",
        "04  BANK A","05  BANK B","06  BANK C","07  SAVE TO SD","08  ROOT TIPS","09  SAMPLE COMMANDS"
    };
    static const uint32_t tones[HELP_PAGES]={
        0x55e6ef,0xffce70,0xb6abff,0x68e4b4,0x75b8ff,0xf5a1d2,0xf6b367,0x59dbe1,0x7be6bc
    };
    static const char *keys[][2]={
        {"PLAY / STOP","Enter / Space"}, {"ERASE","Backspace"},
        {"MINUS / PLUS","Left / Right"}, {"CHOP / LOOP","Up / Down (command history)"},
        {"DATA / SAMPLE","Pick a character / command"}, {"PAD BANK","Cycle A / B / C"},
        {"SHIFT / PAD FX","Uppercase + symbols / Ctrl"}, {"MUTE / 16 LVLS","Ctrl+C / Ctrl+R"},
        {"B1 / B2 / B3","Help / Info / Power menu"}, {"TAP TEMPO","Cycle terminal colors"},
        {"SHIFT+STOP","Exit to stock MPC"}
    };
    static const char *display[][2]={
        {"KNOB 1","Left: tiny and narrow"},
        {"","Middle: compact / right: normal"},
        {"FADER","Up: history / down: live prompt"},
        {"SHIFT","Hold for uppercase or symbols"},
        {"PAD FX","Hold for Ctrl shortcuts"},
        {"BANK B + PAD 2","Hold PAD FX for Ctrl+R"},
        {"CTRL / SHIFT","Red on the HUD while held"},
        {"BANK / LETTER","Active bank and DATA preview"},
        {"TAP TEMPO","Six themes; resets on exit"},
        {"SAMPLE SELECT","Rainbow / Pastel / Comet / Off"}
    };
    const unsigned p=v->help_page;
    uint32_t accent=tones[p];
    fill(0,16,320,224,bg);
    fill(8,23,304,30,title);
    fill(8,23,3,30,accent);
    text_at(17,26,"SAMPLETERM / QUICK GUIDE",fine,title);
    text_at(17,39,titles[p],accent,title);
    for(unsigned n=0;n<HELP_PAGES;n++) fill(258+(int)n*6,41,4,4,n==p?accent:0x577084);
    if(p==0 || p==2) {
        const int rows=p==0?11:10, h=p==0?14:15;
        for(int n=0;n<rows;n++) {
            int y=57+n*h;
            uint32_t row=n%2?bg:line;
            const char *const *entry=p==0?keys[n]:display[n];
            fill(8,y,304,h,row);
            text_at(14,y+2,entry[0],accent,row);
            text_at(110,y+2,entry[1],fg,row);
        }
    } else if(p==1) {
        fill(8,57,304,24,0x473321);
        text_at(14,63,"ROOT SHELL (#) / USE AT YOUR OWN RISK.",amber,0x473321);
        static const char *info[]={
            "SampleTERM itself runs from RAM.",
            "Root commands can permanently alter",
            "system files, projects and user data.",
            "B3: STOP powers off. PLAY cancels.",
            "DATA turn selects; DATA press confirms.",
            "SHIFT+STOP or exit returns to stock.",
            "Debug is off. Manual exports: page 7."
        };
        for(unsigned n=0;n<sizeof info/sizeof *info;n++)
            text_at(14,87+(int)n*16,info[n],fg,bg);
    } else if(p==6) {
        static const char *lines[]={
            "SHIFT+B1   Save terminal text as .txt",
            "SHIFT+B2   Save the LCD image as .jpg",
            "SD folders: SampleTERM/log or /screen",
            "Text includes the retained scrollback.",
            "Only saves when you press the shortcut.",
            "Exports may contain private information.",
            "Review the files before sharing them."
        };
        for(unsigned n=0;n<sizeof lines/sizeof *lines;n++)
            text_at(14,62+(int)n*19,lines[n],n<2?accent:fg,bg);
    } else if(p==7) {
        text_at(14,62,"Can it install an OS now?",accent,bg);
        text_at(14,80,"Plot twist: Linux is already running.",fg,bg);
        fill(8,108,304,33,line);
        text_at(14,111,"CHECK SAMPLETERM'S SERVICE (READ-ONLY)",fine,line);
        text_at(14,126,"systemctl --no-pager status mpc-terminal-ram",accent,line);
        text_at(14,159,"Shows whether the service is running.",fg,bg);
        text_at(14,176,"Inspect units with systemctl list-units.",fg,bg);
    } else if(p==8) {
        static const char *sample_help[]={
            "SAMPLE      Open / cancel the command bar",
            "DATA turn   Browse commands (A to Z)",
            "DATA press  Insert at the cursor. No Enter.",
            "STOP        Space also works in this menu",
            "PLAY        Run after the command bar closes",
            "DATA returns to the previous character.",
            "Nothing moves or reflows on the screen."
        };
        for(unsigned n=0;n<sizeof sample_help/sizeof *sample_help;n++)
            text_at(14,62+(int)n*19,sample_help[n],n<3?accent:fg,bg);
    } else {
        const unsigned bank=p-3;
        text_at(14,62,"PAD BANK cycles A / B / C",fine,bg);
        text_at(14,77,"Hold SHIFT for the second mapping.",fine,bg);
        for(unsigned half=0;half<2;half++) {
            int y=100+(int)half*42;
            fill(8,y,304,39,line);
            text_at(14,y+4,half?"9-16":"1-8",accent,line);
            text_at(14,y+22,"SHIFT",fine,line);
            for(unsigned n=0;n<8;n++) {
                int x=65+(int)n*28;
                glyph(x,y+4,pad_keys[bank][0][half*8+n],fg,line);
                glyph(x,y+22,pad_keys[bank][1][half*8+n],fg,line);
            }
        }
        text_at(14,189,"Characters are shown in physical pad order.",fine,bg);
    }
    fill(8,211,304,1,0x405e75);
    text_at(14,219,"DATA / - +: Pages",fine,bg);
    text_at(178,219,"B1 / PLAY: Back",cyan,bg);
}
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
static void draw_overlay(const struct viewport *v) {
    if(v->overlay==OVERLAY_NONE)return;
    if(v->overlay==OVERLAY_HELP){draw_help(v);return;}
    const uint32_t bg=0x11233d, fg=0xd7e9f4, fine=0x9bb7c8, cyan=0x55e6ef;
    for(int y=54;y<196;y++) for(int x=24;x<296;x++)
        paint_fb[y*LCD_W+x]=(x==24||x==295||y==54||y==195)?cyan:bg;
    if(v->overlay==OVERLAY_ABOUT) {
        text_at(31,58,"ABOUT / OSCILLUNE",fine,bg);
        wave_logo(121,75,cyan);
        wordmark(120,0xe8f2f7,cyan);
        centered(146,SAMPLETERM_VERSION,fg,bg);
        centered(162,"https://github.com/OSCILLUNE/SampleTERM",cyan,bg);
        centered(180,"B2 / PLAY: Back",fine,bg);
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
        centered(180,"B3 / PLAY: Back",fine,bg);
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
        centered(160,"PLAY: Back     B3: Retry",fine,bg);
        return;
    }
    centered(113,"Power off the MPC?",fg,bg);
    centered(131,v->power_select?"  CANCEL    [POWER OFF]":"[CANCEL]      POWER OFF",cyan,bg);
    centered(154,"PLAY: Cancel   STOP: Off",fg,bg);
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
static void draw(struct term *t,const struct viewport *v) {
    const struct theme *th=&themes[v->theme];
    const uint32_t fg=th->fg, muted=0x9ebbd0, cyan=0x55e6ef;
    for(int y=0;y<240;y++) for(int x=0;x<320;x++)
        paint_fb[y*LCD_W+x]=y<16 ? 0x11233d : th->bg;
    const char bank[]={"ABC"[v->bank],0};
    int hx=hud(4,"BANK=",muted);
    hx=hud(hx,bank,cyan);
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
    draw_overlay(v);
    if(v->command_open && v->overlay==OVERLAY_NONE) {
        int screen_y=(v->fader<=2 && cursor>=0 && cursor<rows)?18+cursor*pitch:-1;
        draw_command_bar(v,screen_y,pitch);
    }
    if(v->toast) {
        fill(7,210,306,25,0x16394a);
        centered(217,v->toast,0xbdf5fc,0x16394a);
    }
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
enum { CURSOR_LEFT=256, CURSOR_RIGHT, CURSOR_UP, CURSOR_DOWN, REQUEST_POWEROFF, EXPORT_TEXT, EXPORT_SCREEN, CYCLE_THEME, INSERT_COMMAND, CYCLE_PAD_LIGHTS };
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
        strspn(entry,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -")==length;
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
static int accept_midi(struct term *t, struct parser *p, unsigned char c, unsigned char *down, struct viewport *view) {
    if(!feed(p,c)) return -1;
    int st=p->msg[0], k=p->msg[1], v=p->msg[2];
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
        return press && !was && view->overlay==OVERLAY_NONE ? pad_byte(view->bank,t->shift,view->ctrl,(unsigned)pad) : -1;
    }
    if(st!=0x90 && st!=0x80) return -1;
    int press=st==0x90 && v!=0, was=down[k]; down[k]=press;
    if(k==49) return term_input(t,TERM_SHIFT,press);
    if(k==1) {view->ctrl=press;return -1;}
    if(!press || was) return -1;
    if(view->overlay==OVERLAY_STOPPING)return -1;
    if(view->overlay!=OVERLAY_POWER && view->overlay!=OVERLAY_POWER_ERROR && t->shift) {
        if(k==12)return EXPORT_TEXT;
        if(k==13)return EXPORT_SCREEN;
        if(k==14) {
            view->overlay=view->overlay==OVERLAY_EGG?OVERLAY_NONE:OVERLAY_EGG;
            return -1;
        }
    }
    if(view->overlay==OVERLAY_EGG) {
        if(k==14 || k==82)view->overlay=OVERLAY_NONE;
        return -1;
    }
    if(view->overlay==OVERLAY_POWER) {
        if(k==14 || k==82) view->overlay=OVERLAY_NONE;
        else if(k==81 || (k==111 && view->power_select))return REQUEST_POWEROFF;
        else if(k==111)view->overlay=OVERLAY_NONE;
        return -1;
    }
    if(view->overlay==OVERLAY_POWER_ERROR) {
        if(k==82)view->overlay=OVERLAY_NONE;
        else if(k==14){view->power_select=0;view->overlay=OVERLAY_POWER;}
        return -1;
    }
    if(view->overlay==OVERLAY_HELP) {
        if(k==12 || k==82) view->overlay=OVERLAY_NONE;
        else if(k==54 || k==111) help_step(view,1);
        else if(k==55) help_step(view,-1);
        return -1;
    }
    if(view->overlay==OVERLAY_ABOUT) {
        if(k==13 || k==82)view->overlay=OVERLAY_NONE;
        return -1;
    }
    switch(k) {
    case 6: view->command_open=!view->command_open;view->toast=NULL;return -1;
    case 36: return CYCLE_PAD_LIGHTS;
    case 53: return CYCLE_THEME;
    case 12: view->command_open=0;view->help_page=0;view->overlay=OVERLAY_HELP;return -1;
    case 13: view->command_open=0;view->overlay=OVERLAY_ABOUT;return -1;
    case 14: view->command_open=0;view->power_select=0;view->overlay=OVERLAY_POWER;return -1;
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
    case 9: return term_input(t,TERM_BACKSPACE,0);
    case 55: return CURSOR_LEFT;
    case 54: return CURSOR_RIGHT;
    case 81: if(t->shift){running=0;return -1;} return pad_ctrl(32,view->ctrl);
    }
    return -1;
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
static int export_save(const char *card,const struct stat *original,const struct term *t,int jpg) {
    int dir=export_dir(card,original,jpg);
    if(dir<0)return -1;
    char date[24],name[80];
    time_t ts=time(NULL);
    struct tm utc;
    if(!gmtime_r(&ts,&utc)||!strftime(date,sizeof date,"%Y%m%d-%H%M%SZ",&utc))strcpy(date,"undated");
    int fd=-1;
    for(unsigned i=0;i<100;i++) {
        snprintf(name,sizeof name,"%s-%s-%02u.%s",jpg?"screen":"session",date,i,jpg?"jpg":"txt");
        fd=openat(dir,name,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if(fd>=0 || errno!=EEXIST)break;
    }
    if(fd<0){close(dir);return -1;}
    FILE *f=fdopen(fd,"wb");
    int ok=-1;
    if(f) {
        ok=jpg?write_jpg(f):write_text(f,t);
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
    while(running) {
        struct term t; struct parser p={0}; unsigned char down[128]={0};
        term_init(&t);
        pid_t child=-1; int master=terminal_open_root_shell(&child);
        if(master<0) {perror("root shell PTY");break;}
        draw(&t,&view);
        unsigned scan=0;
        while(running) {
            if(kbd<0 && (++scan%5)==0) {kbd=keyboard_open();if(kbd>=0) memset(&key_state,0,sizeof key_state);}
            struct pollfd f[3]={{master,POLLIN,0},{input,POLLIN,0},{kbd,POLLIN,0}};
            pad_lights_tick(light_fd,&lights);
            const int animating=light_fd>=0&&(lights.mode!=LIGHT_OFF||lights.off<lights.count);
            int rc=poll(f,3,animating?PAD_LIGHT_MS:200);
            if(rc<0 && errno==EINTR) continue;
            if(rc<0) break;
            if(waitpid(child,NULL,WNOHANG)==child) {child=-1;break;}
            if((f[0].revents & (POLLERR|POLLNVAL)) || (f[1].revents & (POLLHUP|POLLERR|POLLNVAL))) break;
            int repaint=expire_toast(&view);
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
                unsigned char buf[256]; ssize_t n=read(input,buf,sizeof buf);
                for(ssize_t i=0;i<n;i++) {
                    int ch=accept_midi(&t,&p,buf[i],down,&view);
                    if(ch==CYCLE_PAD_LIGHTS) {
                        lights.mode=(lights.mode+1)%LIGHT_COUNT;
                        lights.next=0;
                        pad_lights_tick(light_fd,&lights);
                        if(!view.command_open)show_toast(&view,light_fd>=0?
                            pad_light_labels[lights.mode]:"Pad lights unavailable");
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
                    } else if(ch==EXPORT_TEXT || ch==EXPORT_SCREEN) {
                        const int jpg=ch==EXPORT_SCREEN;
                        if(jpg){view.toast=NULL;draw(&t,&view);}
                        int ok=export_save(card,&card_id,&t,jpg);
                        show_toast(&view,ok<0?"Could not save to SD":
                            jpg?"LCD screenshot saved to SD":"Session text saved to SD");
                    } else if(ch==REQUEST_POWEROFF) {
                        view.overlay=OVERLAY_STOPPING;draw(&t,&view);
                        if(request_poweroff()<0)view.overlay=OVERLAY_POWER_ERROR;
                    } else if(ch>=CURSOR_LEFT && ch<=CURSOR_DOWN) cursor_pty(master,ch);
                    else if(ch>=0) {unsigned char b=(unsigned char)ch;send_pty(master,&b,1);}
                }
                repaint=1;
            }
            if(f[2].revents&POLLIN) {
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
            if(repaint) draw(&t,&view);
        }
        close(master);
        if(child>0) {kill(child,SIGHUP);while(waitpid(child,NULL,0)<0 && errno==EINTR){}}
        break; /* exit or Ctrl-D returns to stock, never autologs in again */
    }
    pad_lights_off(light_fd,&lights);
    if(light_fd>=0)close(light_fd);
    close(input);
    if(kbd>=0) close(kbd);
    hw_screen_close();
    return 0;
}
