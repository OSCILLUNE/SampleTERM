/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MPC_PAD_KEYS_H
#define MPC_PAD_KEYS_H
#include <stddef.h>

enum { PAD_BANK_COUNT=3 };
static const unsigned char pad_keys[PAD_BANK_COUNT][2][16]={
    {{97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112},
     {65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80}},
    {{113,114,115,116,117,118,119,120,121,122,91,93,39,92,96,61},
     {81,82,83,84,85,86,87,88,89,90,123,125,34,124,126,43}},
    {{49,50,51,52,53,54,55,56,57,48,45,43,44,46,47,59},
     {33,64,35,36,37,94,38,42,40,41,124,95,60,62,63,58}},
};
static const char *const pad_bank_label[PAD_BANK_COUNT]={"A a-p","B q-z SYM","C 0-9 PUNC"};
static inline int pad_ctrl(int c,int ctrl) {
    if(!ctrl)return c;
    if(c>='a'&&c<='z')return c-'a'+1;
    if(c>='@'&&c<='_')return c&31;
    if(c==' ')return 0;
    if(c=='?')return 127;
    return c;
}
static inline int pad_byte(unsigned bank,int shift,int ctrl,unsigned pad) {
    if(bank>=PAD_BANK_COUNT || pad>=16)return -1;
    return pad_ctrl(pad_keys[bank][shift!=0][pad],ctrl);
}
#endif
