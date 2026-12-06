/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _DEFAULT_SOURCE
#include "terminal.h"
#include <errno.h>
#include <fcntl.h>
#ifdef __APPLE__
#include <util.h>
#else
#include <pty.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

static const char candidates[] =
    "abcdefghijklmnopqrstuvwxyz0123456789 -_./:;!@#$%^&*()+={}[]<>?\\|\"'`~,";
enum { NCANDIDATES=sizeof candidates-1 };
enum { GROUND, ESCAPE, CSI, STRING, STRING_ESC, CHARSET };
void term_init(struct term *t) {
    memset(t, 0, sizeof *t);
    memset(t->cell, ' ', sizeof t->cell);
    t->cursor=1;
}
char term_candidate(const struct term *t) {
    unsigned char ch=(unsigned char)candidates[t->sel];
    return t->shift && ch>='a' && ch<='z' ? (char)(ch-'a'+'A') : (char)ch;
}
int term_input(struct term *t, enum term_action a, int delta) {
    switch (a) {
    case TERM_ROTATE: t->sel=(t->sel+NCANDIDATES+(delta%NCANDIDATES))%NCANDIDATES; break;
    case TERM_SHIFT: t->shift=delta!=0; break;
    case TERM_DATA: return (unsigned char)term_candidate(t);
    case TERM_PLAY: return '\r';
    case TERM_BACKSPACE: return 0x7f;
    case TERM_INTERRUPT: return 3;
    }
    return -1;
}
static void down(struct term *t) {
    if (t->row+1 < TERM_ROWS) ++t->row;
    else {
        memcpy(t->history[t->history_next],t->cell[0],TERM_COLS);
        t->history_next=(t->history_next+1)%TERM_HISTORY;
        if(t->history_count<TERM_HISTORY) ++t->history_count;
        if(t->live_history<TERM_HISTORY) ++t->live_history;
        memmove(t->cell[0], t->cell[1], (TERM_ROWS-1)*TERM_COLS);
        memset(t->cell[TERM_ROWS-1], ' ', TERM_COLS);
    }
}
const char *term_line(const struct term *t,int index) {
    if(index<0) return NULL;
    int h=(int)t->history_count;
    if(index<h) return t->history[(t->history_next+TERM_HISTORY-t->history_count+(unsigned)index)%TERM_HISTORY];
    index-=h;
    return index<TERM_ROWS?t->cell[index]:NULL;
}
int term_view_first(const struct term *t,int rows,unsigned fader) {
    int last=t->row;
    for(int y=TERM_ROWS-1;y>last;y--) {
        int nonblank=0;
        for(int x=0;x<TERM_COLS;x++) if(t->cell[y][x]!=' ') {nonblank=1;break;}
        if(nonblank){last=y;break;}
    }
    int tail=(int)t->history_count + last - rows + 1;
    const int live_floor=(int)t->history_count-(int)t->live_history;
    if(tail<live_floor) tail=live_floor;
    if(fader>127) fader=127;
    return (tail*(int)(127-fader)+63)/127;
}
static int clamp(int x, int n) { return x<0 ? 0 : x>=n ? n-1 : x; }
static void push_param(struct term *t) {
    if (t->nparam < sizeof t->param/sizeof t->param[0])
        t->param[t->nparam++]=t->have_num ? t->num : 0;
    t->num=t->have_num=0;
}
static void csi(struct term *t, unsigned char end) {
    const int had_wrap=t->wrap;
    push_param(t);
    int p=(int)t->param[0], n=p?p:1, q=t->nparam>1?(int)t->param[1]:0;
    t->wrap=0;
    switch (end) {
    case 'A': t->row=clamp(t->row-n,TERM_ROWS); break;
    case 'B': case 'e': t->row=clamp(t->row+n,TERM_ROWS); break;
    case 'C': case 'a': t->col=clamp(t->col+n,TERM_COLS); break;
    case 'D': t->col=clamp(t->col-n,TERM_COLS); break;
    case 'E': t->row=clamp(t->row+n,TERM_ROWS); t->col=0; break;
    case 'F': t->row=clamp(t->row-n,TERM_ROWS); t->col=0; break;
    case 'G': case '\x60': t->col=clamp(n-1,TERM_COLS); break;
    case 'd': t->row=clamp(n-1,TERM_ROWS); break;
    case 'H': case 'f': t->row=clamp(n-1,TERM_ROWS); t->col=clamp(q-1,TERM_COLS); break;
    case 'K':
        if (p==0) memset(&t->cell[t->row][t->col], ' ', TERM_COLS-t->col);
        else if (p==1) memset(t->cell[t->row], ' ', t->col+1);
        else if (p==2) memset(t->cell[t->row], ' ', TERM_COLS);
        break;
    case 'J': {
        unsigned idx=(unsigned)(t->row*TERM_COLS+t->col);
        char *screen=(char *)t->cell;
        if (p==0) memset(screen+idx, ' ', sizeof t->cell-idx);
        else if (p==1) memset(screen, ' ', idx+1);
        else if (p==2) memset(t->cell, ' ', sizeof t->cell);
        else if(p==3) t->history_count=t->history_next=t->live_history=0;
        if (p==2 || (p==0 && idx==0)) {
            /* The live viewport must not pull old history above a freshly cleared screen. */
            t->live_history=0;
            ++t->clear_serial;
        }
        break;
    }
    case 'X':
        if (n>TERM_COLS-t->col) n=TERM_COLS-t->col;
        memset(&t->cell[t->row][t->col], ' ', (size_t)n);
        break;
    case 's': t->saved_row=t->row; t->saved_col=t->col; break;
    case 'u': t->row=t->saved_row; t->col=t->saved_col; break;
    case 'h': case 'l':
        if (t->private_mode && p==25) t->cursor=end=='h';
        t->wrap=had_wrap;
        break;
    default: t->wrap=had_wrap; break;
    }
}
static void feed(struct term *t, unsigned char ch) {
    if (t->state==STRING || t->state==STRING_ESC) {
        if (ch==7 || (t->state==STRING_ESC && ch=='\\')) t->state=GROUND;
        else t->state=ch==27 ? STRING_ESC : STRING;
        return;
    }
    if (ch==27) { t->state=ESCAPE; return; }
    if (t->state==CHARSET) { t->state=GROUND; return; }
    if (t->state==ESCAPE) {
        t->state=GROUND;
        switch (ch) {
        case '[': t->state=CSI; t->num=t->nparam=t->have_num=t->private_mode=0; break;
        case ']': case 'P': case '^': case '_': t->state=STRING; break;
        case '(': case ')': t->state=CHARSET; break;
        case '7': t->saved_row=t->row; t->saved_col=t->col; break;
        case '8': t->row=t->saved_row; t->col=t->saved_col; t->wrap=0; break;
        case 'D': down(t); t->wrap=0; break;
        case 'E': down(t); t->col=0; t->wrap=0; break;
        case 'c': {
            unsigned sel=t->sel, shift=t->shift, serial=t->clear_serial+1u;
            term_init(t); t->sel=sel; t->shift=shift; t->clear_serial=serial;
            break;
        }
        default: break;
        }
        return;
    }
    if (t->state==CSI) {
        if (ch>='0' && ch<='9') {
            if (t->num<=9999) t->num=t->num*10+(unsigned)(ch-'0');
            t->have_num=1;
        } else if (ch==';') push_param(t);
        else if (ch=='?' && !t->nparam && !t->have_num) t->private_mode=1;
        else if (ch>=0x40 && ch<=0x7e) { csi(t,ch); t->state=GROUND; }
        else if (ch==0x18 || ch==0x1a) t->state=GROUND;
        return;
    }
    switch (ch) {
    case '\r': t->col=0; t->wrap=0; return;
    case '\n': case '\v': case '\f': down(t); t->wrap=0; return;
    case '\b': if (t->col && !t->wrap) --t->col; t->wrap=0; return;
    case '\t': t->col=clamp((t->col/8+1)*8,TERM_COLS); t->wrap=0; return;
    default: break;
    }
    if (ch<0x20 || ch>0x7e) return;
    if (t->wrap) { t->col=0; down(t); t->wrap=0; }
    t->cell[t->row][t->col]=(char)ch;
    if (t->col+1==TERM_COLS) t->wrap=1;
    else ++t->col;
}
void term_feed(struct term *t, const void *buf, size_t len) {
    const unsigned char *p=buf;
    for (size_t i=0;i<len;++i) feed(t,p[i]);
}

int terminal_open_login(const char *path, pid_t *pid) {
    static const char *const paths[]={"/bin/login","/usr/bin/login","/sbin/login","/usr/sbin/login"};
    if (!pid) { errno=EINVAL; return -1; }
    if (!path) {
        for (size_t i=0;i<sizeof paths/sizeof paths[0];++i)
            if (access(paths[i],X_OK)==0) {path=paths[i]; break;}
        if (!path) {errno=ENOENT; return -1;}
    } else if (access(path,X_OK)<0) return -1;
    struct winsize sz={.ws_row=TERM_ROWS,.ws_col=TERM_COLS,.ws_xpixel=312,.ws_ypixel=216};
    int master;
    pid_t p=forkpty(&master,NULL,NULL,&sz);
    if (p<0) return -1;
    if (p==0) {
        struct termios a;
        if (tcgetattr(STDIN_FILENO,&a)==0) {
            a.c_cc[VERASE]=0x7f;
            (void)tcsetattr(STDIN_FILENO,TCSANOW,&a);
        }
        (void)setenv("TERM","vt100",1);
        (void)setenv("LC_ALL","C",1);
        /* No -f or pre-authenticated username: this must be the real login. */
        execl(path,"login",(char *)NULL);
        static const char msg[]="Unable to start system login\r\n";
        (void)write(STDERR_FILENO,msg,sizeof msg-1);
        _exit(127);
    }
    int fl=fcntl(master,F_GETFD);
    if (fl>=0) (void)fcntl(master,F_SETFD,fl|FD_CLOEXEC);
    *pid=p;
    return master;
}
