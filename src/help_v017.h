/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_HELP_V017_H
#define SAMPLETERM_HELP_V017_H

_Static_assert(HELP_PAGES==11, "SampleTERM Quick Guide has eleven pages");

/* QR content: https://oscillune.github.io/SampleTERM/#samplecheck */
static void draw_help_qr(void) {
    static const char qr[33][34]={
        "#######..#.#....#.###..#..#######",
        "#.....#...###..##.#..##.#.#.....#",
        "#.###.#.#.....#.....##....#.###.#",
        "#.###.#.####...#..#...###.#.###.#",
        "#.###.#.#..#..####..#..#..#.###.#",
        "#.....#.##.#......##.##.#.#.....#",
        "#######.#.#.#.#.#.#.#.#.#.#######",
        "........##....#.#.####..#........",
        "#.#####...#.###.##.##.#.#.#####..",
        "#.#......#.###.###.#####..##.##.#",
        "#.#.###.....######..###..##.#.##.",
        "..#.#...#...##..###..##.###.###..",
        "#.##..####.#..#.#..#..##...###.##",
        "#.#.##.#.####..#..#..#.#..##.####",
        ".#########.###.##...###..##..###.",
        "..####.#..#....#...#.##..##.###..",
        ".##.#.###....###.#.#..####.####.#",
        "#......#.#..#.....####.#..##.##.#",
        "#..##.####.#.####.#.#......##.##.",
        ".###...#..#...#.#..############..",
        "##..#.##.##.##....#...#.##.#.#...",
        "##......#..######..##..#.##..##.#",
        "#.#####...###.#..##.#.#..####.##.",
        "#..#.#....#.#.#.#.##.#..####.####",
        "#.#####.....#....##...#.#####.#..",
        "........#.##....#####...#...#.###",
        "#######..##.##.###...#.##.#.#.##.",
        "#.....#.#..#.#.#.#####.##...####.",
        "#.###.#.#.#...#.#..#..#.######.##",
        "#.###.#.###..#.#.#####.#.#..#####",
        "#.###.#.#...#..###..###.####.##..",
        "#.....#..#.#...#..#.###.....###..",
        "#######.#.#....#.#.....#####.###.",
    };
    enum { scale=3, quiet=4, side=33, x0=12, y0=66 };
    fill(x0,y0,(side+quiet*2)*scale,(side+quiet*2)*scale,0xffffff);
    for(int y=0;y<side;y++)for(int x=0;x<side;x++)
        if(qr[y][x]=='#')fill(x0+(quiet+x)*scale,y0+(quiet+y)*scale,scale,scale,0x000000);
}
static void draw_help(const struct viewport *v) {
    const uint32_t bg=0x0b1624, title=0x14283b, line=0x162638;
    const uint32_t fg=0xd7e9f4, fine=0xaac2d7, cyan=0x55e6ef, amber=0xffce70;
    static const char *titles[HELP_PAGES]={
        "01  KEYS","02  DISPLAY & MODIFIERS","03  BANK A","04  BANK B",
        "05  BANK C","06  SAVE TO SD","07  ROOT TIPS","08  SAMPLE COMMANDS",
        "09  SAMPLECHECK","10  INFO & SAFETY","11  LINKS & LICENSE"
    };
    static const uint32_t tones[HELP_PAGES]={
        0x55e6ef,0xb6abff,0x68e4b4,0x75b8ff,0xf5a1d2,0xf6b367,0x59dbe1,0x7be6bc,
        0x55e6ef,0xffce70,0xeaf0f9
    };
    static const char *keys[][2]={
        {"PLAY / STOP","Enter / Space"}, {"ERASE","Backspace / hold to repeat"},
        {"MINUS / PLUS","Left / Right"}, {"CHOP / LOOP","Up / Down (command history)"},
        {"DATA / SAMPLE","Pick a character / command"},
        {"SHIFT+SAMPLE","Open SampleCHECK"}, {"PAD BANK","Cycle A / B / C"},
        {"SHIFT+PAD BANK","Open character grid"}, {"NOTE REPEAT","Tab / Bash completion"},
        {"SEQ / KNOB FX","Type / or - in any bank"},
        {"SHIFT / PAD FX","Uppercase + symbols / Ctrl"}, {"MUTE / 16 LVLS","Ctrl+C / Ctrl+R"},
        {"B1 / B2 / B3","Help / Info / Power menu"}
    };
    static const char *display[][2]={
        {"KNOB 1","Tiny / compact / normal"},
        {"FADER","Up: history / down: live prompt"},
        {"SHIFT","Hold for uppercase or symbols"},
        {"PAD FX","Hold for Ctrl shortcuts"},
        {"BANK B + PAD 2","Hold PAD FX for Ctrl+R"},
        {"CTRL / SHIFT","Red on the HUD while held"},
        {"ABC LAMPS","Active character bank"},
        {"SD:RW / RO / --","Writable / read-only / absent"},
        {"TAP TEMPO","Nine themes; resets on exit"},
        {"SAMPLE SELECT","RGB effects / SampleTERM scroll"},
        {"SHIFT+STOP","Exit to stock MPC"}
    };
    const unsigned p=v->help_page<HELP_PAGES?v->help_page:0;
    uint32_t accent=tones[p];
    fill(0,16,320,224,bg);
    fill(8,23,304,30,title);
    fill(8,23,3,30,accent);
    text_at(17,26,"SAMPLETERM / QUICK GUIDE",fine,title);
    text_at(17,39,titles[p],accent,title);
    for(unsigned n=0;n<HELP_PAGES;n++) fill(247+(int)n*6,41,4,4,n==p?accent:0x577084);
    if(p==0 || p==1) {
        const int rows=p==0?(int)(sizeof keys/sizeof keys[0]):(int)(sizeof display/sizeof display[0]);
        const int h=p==0?FONT_S_H:14;
        for(int n=0;n<rows;n++) {
            int y=(p==0?55:57)+n*h;
            uint32_t row=n%2?bg:line;
            const char *const *entry=p==0?keys[n]:display[n];
            fill(8,y,304,h,row);
            text_at(14,y+(p==0?0:2),entry[0],accent,row);
            text_at(110,y+(p==0?0:2),entry[1],fg,row);
        }
    } else if(p==9) {
        fill(8,57,304,24,0x473321);
        text_at(14,63,"ROOT SHELL (#) / USE AT YOUR OWN RISK.",amber,0x473321);
        static const char *info[]={
            "SampleTERM itself runs from RAM.",
            "Root commands can permanently alter",
            "system files, projects and user data.",
            "B3 or rear POWER opens power menu.",
            "In menu: STOP cancels; PLAY powers off.",
            "DATA turn selects; DATA press confirms.",
            "SHIFT+STOP or exit returns to stock.",
            "Debug is off. Manual exports: page 6."
        };
        for(unsigned n=0;n<sizeof info/sizeof *info;n++)
            text_at(14,87+(int)n*16,info[n],fg,bg);
    } else if(p==5) {
        static const char *lines[]={
            "SHIFT+B1   Save text or diagnostic report",
            "SHIFT+B2   Save the LCD image as .jpg",
            "SHIFT+B3   Dump all in SampleCHECK",
            "SD folders: SampleTERM/log or /screen",
            "Text includes the retained scrollback.",
            "Only saves when you press the shortcut.",
            "Exports may contain private information.",
            "Review the files before sharing them."
        };
        for(unsigned n=0;n<sizeof lines/sizeof *lines;n++)
            text_at(14,62+(int)n*18,lines[n],n<3?accent:fg,bg);
    } else if(p==6) {
        text_at(14,62,"Can it install an OS now?",accent,bg);
        text_at(14,80,"Plot twist: Linux is already running.",fg,bg);
        fill(8,108,304,33,line);
        text_at(14,111,"CHECK SAMPLETERM'S SERVICE (READ-ONLY)",fine,line);
        text_at(14,126,"systemctl --no-pager status mpc-terminal-ram",accent,line);
        text_at(14,159,"Shows whether the service is running.",fg,bg);
        text_at(14,176,"Inspect units with systemctl list-units.",fg,bg);
    } else if(p==7) {
        static const char *sample_help[]={
            "SAMPLE      Open / cancel the command bar",
            "DATA turn   Browse 50 presets (A to Z)",
            "DATA press  Insert at the cursor. No Enter.",
            "STOP        Space also works in this menu",
            "PLAY        Run after the command bar closes",
            "DATA returns to the previous character.",
            "Nothing moves or reflows on the screen."
        };
        for(unsigned n=0;n<sizeof sample_help/sizeof *sample_help;n++)
            text_at(14,62+(int)n*19,sample_help[n],n<3?accent:fg,bg);
    } else if(p==8) {
        static const char *check_help[]={
            "SHIFT+SAMPLE opens SampleCHECK",
            "Check controls, audio, LCD and USB.",
            "Inspect system, storage and network.",
            "DATA browses / PLAY opens / STOP backs out.",
            "SHIFT+B1   Save this diagnostic as TXT",
            "SHIFT+B2   Save the LCD image as JPG",
            "SHIFT+B3   Save full SampleCHECK TXT",
            "Review exported files before sharing."
        };
        for(unsigned n=0;n<sizeof check_help/sizeof *check_help;n++)
            text_at(14,60+(int)n*18,check_help[n],n==0 || (n>=4 && n<=6)?accent:fg,bg);
    } else if(p==10) {
        draw_help_qr();
        text_at(152,72,"SAMPLECHECK GUIDE",accent,bg);
        text_at(152,92,"Scan for instructions",fg,bg);
        text_at(152,117,"OSCILLUNE",accent,bg);
        text_at(146,134,"https://oscillune.github.io/",fg,bg);
        text_at(152,161,"GPL-3.0-or-later",fg,bg);
        text_at(152,179,"(c) 2026 OSCILLUNE",fine,bg);
    } else {
        const unsigned bank=p-2;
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
    text_at(178,219,"B1 / STOP: Back",cyan,bg);
}

#endif
