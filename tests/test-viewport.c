#include "terminal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    struct term t; term_init(&t);
    assert(term_view_first(&t,18,0)==0 && term_view_first(&t,18,127)==0);
    for(int i=0;i<420;i++) {
        char row[32];
        int n=snprintf(row,sizeof row,"row%03d\r\n",i);
        term_feed(&t,row,(size_t)n);
    }
    term_feed(&t,"ready$",6);
    assert(t.history_count==TERM_HISTORY);
    assert(strncmp(term_line(&t,0),"row147",6)==0);
    int end=term_view_first(&t,18,0);
    assert(end==TERM_HISTORY);
    assert(strncmp(term_line(&t,end+17),"ready$",6)==0);
    assert(term_view_first(&t,18,127)==0);
    assert(term_view_first(&t,18,60)>0 && term_view_first(&t,18,60)<end);
    assert(term_view_first(&t,24,0)==end-6);
    /* Real BusyBox clear uses ESC [ H followed by ESC [ J. */
    const unsigned serial=t.clear_serial;
    const char clear[]="\033[H\033[J# ";
    term_feed(&t,clear,sizeof clear-1);
    assert(t.clear_serial==serial+1 && t.history_count==TERM_HISTORY);
    assert(term_view_first(&t,18,0)==TERM_HISTORY);
    assert(term_view_first(&t,24,0)==TERM_HISTORY);
    assert(term_view_first(&t,27,0)==TERM_HISTORY);
    assert(term_view_first(&t,18,127)==0);
    assert(!strncmp(term_line(&t,TERM_HISTORY),"# ",2));
    assert(!strncmp(term_line(&t,0),"row147",6));
    term_feed(&t,"\033[2;1H\033[J",9);
    assert(t.clear_serial==serial+1);
    term_feed(&t,"\033[3J",4);assert(t.history_count==0);

    puts("PASS: scrollback rollover, both stops, compact viewport, ANSI clear");
}
