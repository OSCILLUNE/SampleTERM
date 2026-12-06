#include "pad_keys.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    int seen[128]={0};
    seen[' ']=1;
    for(unsigned b=0;b<PAD_BANK_COUNT;b++) for(int s=0;s<2;s++)
        for(unsigned p=0;p<16;p++) seen[pad_byte(b,s,0,p)]=1;
    for(int c=32;c<127;c++){if(!seen[c])printf("missing %c\n",c);assert(seen[c]);}
    assert(pad_byte(1,0,1,1)==18);  /* Ctrl+r */
    assert(pad_byte(1,1,1,1)==18);  /* Ctrl+Shift+R */
    assert(pad_byte(1,0,0,14)==96 && pad_byte(1,1,0,14)==126);
    assert(pad_byte(2,1,0,10)==124);
    for(unsigned b=0;b<PAD_BANK_COUNT;b++) assert(pad_bank_label[b][0]=='A'+(int)b);
    puts("PASS: all printable ASCII, Ctrl+R, special Shift mappings");
}
