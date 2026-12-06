#include "terminal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void out(struct term *t, const char *s) { term_feed(t,s,strlen(s)); }
int main(void) {
    struct term t;
    term_init(&t);
    assert(term_candidate(&t)=='a');
    assert(term_input(&t,TERM_ROTATE,1)==-1 && term_candidate(&t)=='b');
    assert(term_input(&t,TERM_SHIFT,1)==-1 && term_candidate(&t)=='B');
    assert(term_input(&t,TERM_DATA,0)=='B');
    assert(term_input(&t,TERM_SHIFT,0)==-1 && term_candidate(&t)=='b');
    assert(term_input(&t,TERM_PLAY,0)=='\r');
    assert(term_input(&t,TERM_BACKSPACE,0)==0x7f);
    term_input(&t,TERM_ROTATE,-2);
    assert(term_candidate(&t)==',');
    term_input(&t,TERM_ROTATE,1);
    assert(term_candidate(&t)=='a');
    out(&t,"login: bob\r\nPassword: ");
    assert(memcmp(t.cell[0],"login: bob",10)==0);
    assert(memcmp(t.cell[1],"Password: ",10)==0);
    out(&t,"\033["); out(&t,"2J\033[H\033[32mHi\033[0m\r\n");
    assert(memcmp(t.cell[0],"Hi ",3)==0 && t.row==1 && t.col==0);
    out(&t,"abc\bZ");
    assert(memcmp(t.cell[1],"abZ",3)==0);
    out(&t,"\033[2D\033[K");
    assert(memcmp(t.cell[1],"a  ",3)==0);
    out(&t,"\033[?25l\033]0;not visible\007X");
    assert(memcmp(t.cell[1],"aX ",3)==0 && !t.cursor);
    out(&t,"\033[?25h\033[18;1Hbottom\r\nnext");
    assert(t.cursor && memcmp(t.cell[TERM_ROWS-2],"bottom",6)==0);
    assert(memcmp(t.cell[TERM_ROWS-1],"next",4)==0);
    puts("terminal grid and controls: OK");
}
