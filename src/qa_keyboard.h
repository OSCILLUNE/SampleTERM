/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef QA_KEYBOARD_H
#define QA_KEYBOARD_H
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <errno.h>

struct keyboard { unsigned shift, ctrl, alt; int caps; };

/* Only a genuine USB evdev keyboard interface, not tablet or consumer controls. */
static int keyboard_open(void) {
    char path[64],name[128];
    struct input_id id={0};
    for(int i=0;i<64;i++) {
        snprintf(path,sizeof path,"/dev/input/event%d",i);
        int fd=open(path,O_RDONLY|O_NONBLOCK|O_CLOEXEC);
        if(fd<0) continue;
        unsigned char bits[(KEY_MAX+8)/8]={0};
        memset(name,0,sizeof name);
        if(ioctl(fd,EVIOCGID,&id)==0 && id.bustype==BUS_USB &&
           ioctl(fd,EVIOCGBIT(EV_KEY,sizeof bits),bits)>0 &&
           (bits[KEY_A/8]&(1u<<(KEY_A%8))) && (bits[KEY_ENTER/8]&(1u<<(KEY_ENTER%8))) &&
           ioctl(fd,EVIOCGNAME(sizeof name),name)>0) {
            if(ioctl(fd,EVIOCGRAB,1)<0) {close(fd);continue;}
            fprintf(stderr,"USB keyboard: %s (%s)\n",name,path);
            return fd;
        }
        close(fd);
    }
    return -1;
}

#define PAIR(code,a,b) [code]={a,b}
static const unsigned char keys[KEY_MAX+1][2]={
    PAIR(KEY_Q,'q','Q'),PAIR(KEY_W,'w','W'),PAIR(KEY_E,'e','E'),PAIR(KEY_R,'r','R'),
    PAIR(KEY_T,'t','T'),PAIR(KEY_Y,'y','Y'),PAIR(KEY_U,'u','U'),PAIR(KEY_I,'i','I'),
    PAIR(KEY_O,'o','O'),PAIR(KEY_P,'p','P'),PAIR(KEY_A,'a','A'),PAIR(KEY_S,'s','S'),
    PAIR(KEY_D,'d','D'),PAIR(KEY_F,'f','F'),PAIR(KEY_G,'g','G'),PAIR(KEY_H,'h','H'),
    PAIR(KEY_J,'j','J'),PAIR(KEY_K,'k','K'),PAIR(KEY_L,'l','L'),PAIR(KEY_Z,'z','Z'),
    PAIR(KEY_X,'x','X'),PAIR(KEY_C,'c','C'),PAIR(KEY_V,'v','V'),PAIR(KEY_B,'b','B'),
    PAIR(KEY_N,'n','N'),PAIR(KEY_M,'m','M'),
    PAIR(KEY_1,'1','!'),PAIR(KEY_2,'2','@'),PAIR(KEY_3,'3','#'),PAIR(KEY_4,'4','$'),
    PAIR(KEY_5,'5','%'),PAIR(KEY_6,'6','^'),PAIR(KEY_7,'7','&'),PAIR(KEY_8,'8','*'),
    PAIR(KEY_9,'9','('),PAIR(KEY_0,'0',')'),PAIR(KEY_MINUS,'-','_'),PAIR(KEY_EQUAL,'=','+'),
    PAIR(KEY_LEFTBRACE,'[','{'),PAIR(KEY_RIGHTBRACE,']','}'),
    PAIR(KEY_BACKSLASH,92,'|'),PAIR(KEY_SEMICOLON,';',':'),PAIR(KEY_APOSTROPHE,39,34),
    PAIR(KEY_GRAVE,96,'~'),PAIR(KEY_COMMA,',','<'),PAIR(KEY_DOT,'.','>'),PAIR(KEY_SLASH,'/','?'),
    PAIR(KEY_SPACE,' ',' '),PAIR(KEY_TAB,'\t','\t'),PAIR(KEY_ESC,27,27),
    PAIR(KEY_ENTER,'\r','\r'),PAIR(KEY_KPENTER,'\r','\r'),PAIR(KEY_BACKSPACE,127,127),
    PAIR(KEY_KP0,'0','0'),PAIR(KEY_KP1,'1','1'),PAIR(KEY_KP2,'2','2'),PAIR(KEY_KP3,'3','3'),
    PAIR(KEY_KP4,'4','4'),PAIR(KEY_KP5,'5','5'),PAIR(KEY_KP6,'6','6'),PAIR(KEY_KP7,'7','7'),
    PAIR(KEY_KP8,'8','8'),PAIR(KEY_KP9,'9','9'),PAIR(KEY_KPDOT,'.','.'),
    PAIR(KEY_KPSLASH,'/','/'),PAIR(KEY_KPASTERISK,'*','*'),PAIR(KEY_KPMINUS,'-','-'),PAIR(KEY_KPPLUS,'+','+')
};
#undef PAIR
static size_t keyboard_translate(struct keyboard *k,const struct input_event *e,unsigned char out[8]) {
    if(e->type==EV_SYN && e->code==SYN_DROPPED) {k->shift=k->ctrl=k->alt=0;return 0;}
    if(e->type!=EV_KEY || e->code>KEY_MAX) return 0;
    unsigned *mod=NULL, mask=0;
    switch(e->code) {
        case KEY_LEFTSHIFT: case KEY_RIGHTSHIFT: mod=&k->shift;mask=e->code==KEY_LEFTSHIFT?1:2;break;
        case KEY_LEFTCTRL: case KEY_RIGHTCTRL: mod=&k->ctrl;mask=e->code==KEY_LEFTCTRL?1:2;break;
        case KEY_LEFTALT: case KEY_RIGHTALT: mod=&k->alt;mask=e->code==KEY_LEFTALT?1:2;break;
        case KEY_CAPSLOCK: if(e->value==1) k->caps=!k->caps;return 0;
    }
    if(mod) {*mod=e->value?(*mod|mask):(*mod&~mask);return 0;}
    if(e->value!=1 && e->value!=2) return 0;
    const char *seq=NULL;
    switch(e->code) {
        case KEY_LEFT: seq="\033[D";break; case KEY_RIGHT: seq="\033[C";break;
        case KEY_UP: seq="\033[A";break; case KEY_DOWN: seq="\033[B";break;
        case KEY_HOME: seq="\033[H";break; case KEY_END: seq="\033[F";break;
        case KEY_DELETE: seq="\033[3~";break;
        case KEY_PAGEUP: seq="\033[5~";break;case KEY_PAGEDOWN: seq="\033[6~";break;
    }
    if(seq) {size_t n=strlen(seq);memcpy(out,seq,n);return n;}
    unsigned char base=keys[e->code][0];
    if(!base) return 0;
    int letter=base>='a'&&base<='z';
    int upper=(k->shift!=0)^(letter&&k->caps);
    unsigned char c=keys[e->code][upper];
    if(k->ctrl && letter)c=(unsigned char)(base-'a'+1);
    else if(k->ctrl && c==' ')c=0;
    size_t n=0;
    if(k->alt) out[n++]=27;
    out[n++]=c;
    return n;
}
#endif
