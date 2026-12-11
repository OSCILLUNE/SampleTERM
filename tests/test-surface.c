/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "surface.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include "pad_lights.h"

static int is_black(struct pad_rgb c)
{
    return !c.r && !c.g && !c.b;
}

static void test_pad_lights(void)
{
    /* Frame 0 is an inter-word pause. S comes in from the right, oriented
       correctly; T in TERM uses a separate colour. */
    for(unsigned p=0;p<16;p++)assert(is_black(pad_light_pixel(LIGHT_SCROLL,0,p)));
    assert(!is_black(pad_light_pixel(LIGHT_SCROLL,3,15)));
    assert(is_black(pad_light_pixel(LIGHT_SCROLL,3,14)));
    const struct pad_rgb sample=pad_light_pixel(LIGHT_SCROLL,12,12);
    const struct pad_rgb term=pad_light_pixel(LIGHT_SCROLL,84,12);
    assert(sample.r>sample.b && term.b>term.r);
    assert(is_black(pad_light_pixel(LIGHT_SCROLL,12,15)));
    assert(!is_black(pad_light_pixel(LIGHT_SCROLL,12,0)));
    for(unsigned p=0;p<16;p++)assert(is_black(pad_light_pixel(LIGHT_SCROLL,147,p)));
    assert(LIGHT_RAINBOW==0 && !is_black(pad_light_pixel(LIGHT_RAINBOW,0,0)));
    struct pad_lights l={.mode=LIGHT_RAINBOW,.frame=3};
    pad_lights_build(&l);
    assert(l.count==PAD_LIGHT_FRAME && l.off==0);
    assert(l.bytes[FADER_LIGHT_OFFSET]==0xf0 && l.bytes[FADER_LIGHT_OFFSET+4]==0x65);
    assert(l.bytes[FADER_LIGHT_OFFSET+7]==16 && l.bytes[FADER_LIGHT_OFFSET+11]==0xf7);
    for(unsigned mode=LIGHT_RAINBOW;mode<=LIGHT_SCROLL;mode++){
        unsigned has_glow=0;
        for(unsigned t=0;t<240;t++){
            struct pad_rgb fader=fader_light_pixel(mode,t);
            assert(fader.r<=63 && fader.g<=63 && fader.b<=63);
            has_glow|=!is_black(fader);
        }
        assert(has_glow);
    }
    assert(is_black(fader_light_pixel(LIGHT_OFF,0)));
    for(unsigned p=0;p<16;p++){
        assert(l.bytes[p*12]==0xf0 && l.bytes[p*12+4]==0x65);
        assert(l.bytes[p*12+7]==p && l.bytes[p*12+11]==0xf7);
    }
    const unsigned char expected_cc[20]={9,11,55,54,49,35,36,53,1,0,74,40,6,7,75,43,73,80,81,82};
    for(unsigned i=0;i<BUTTON_LIGHT_COUNT;i++){
        unsigned o=192+i*3;
        assert(l.bytes[o]==0xb0 && l.bytes[o+1]==expected_cc[i]);
        assert(l.bytes[o+2]==((i<16 || i==18)?1u:0u));
    }
    /* Ensure the real, fixed pad numbering never jumps at a turn or wrap.
       The orthogonal button pattern uses the same path transposed. */
    const unsigned initial[]={0,1,2,3,7,6,5,4};
    assert(COMET_PATH_LEN>32);
    for(unsigned step=0;step<COMET_PATH_LEN;step++){
        unsigned p=comet_path_point(step,0),q=comet_path_point(step+1,0);
        int dx=(int)(p%4)-(int)(q%4),dy=(int)(p/4)-(int)(q/4);
        assert((dx==0 && (dy==1 || dy==-1)) || (dy==0 && (dx==1 || dx==-1)));
        assert(comet_path_point(step,1)==(p%4)*4+p/4);
        assert(comet_tail(step*COMET_STEP,p,0)==4);
        assert(button_light_level(LIGHT_COMET,step*COMET_STEP,comet_path_point(step,1))==2);
        if(step<sizeof initial/sizeof *initial)assert(initial[step]==p);
    }
    assert(comet_path_point(15,0)==12 && comet_path_point(16,0)==8);
    unsigned horizontal[2]={0},vertical[2]={0};
    for(unsigned step=0;step<COMET_PATH_LEN;step++){
        const unsigned p=comet_path_point(step,1);
        const unsigned prev=comet_path_point(step+COMET_PATH_LEN-1u,1);
        for(unsigned col=0;col<2;col++){
            const unsigned frame=step*COMET_STEP;
            unsigned expected=0;
            for(unsigned row=0;row<4;row++){
                const unsigned tail=comet_tail(frame,row*4u+2u+col,1);
                if(tail>expected)expected=tail;
            }
            assert(comet_transport_tail(frame,col)==expected);
            assert(comet_transport_tail(frame,col+2u)==expected);
            if(p%4u==2u+col){
                assert(expected==4u);
                if(p/4u==prev/4u)horizontal[col]++;
                else vertical[col]++;
            }
        }
    }
    for(unsigned col=0;col<2;col++)assert(horizontal[col] && vertical[col]);
    unsigned red=0,green=0,white_transport=0;
    for(unsigned t=0;t<128;t++){
        const struct pad_rgb c=pastel_transport_mix(t);
        const unsigned rec=button_light_level(LIGHT_PASTEL,t,16);
        const unsigned stop=button_light_level(LIGHT_PASTEL,t,18);
        const unsigned play=button_light_level(LIGHT_PASTEL,t,19);
        assert(button_light_level(LIGHT_PASTEL,t,17)==rec);
        if(rec){assert(c.r>c.g && c.r>c.b);red++;}
        if(play){assert(c.g>c.r && c.g>c.b);green++;}
        if(stop){assert(c.b+28u>=c.r || c.r-c.b<=66u);white_transport++;}
        assert(!(rec && play));
    }
    assert(red && green && white_transport);

    assert(comet_tail(12,3,0)==3 && comet_tail(12,2,0)==2 && comet_tail(12,1,0)==1);
    unsigned overlap=0;
    for(unsigned t=0;t<40;t++){
        const unsigned l0=button_light_level(LIGHT_RAINBOW,t,2);
        const unsigned l1=button_light_level(LIGHT_RAINBOW,t,3);
        assert(l0||l1);
        if(l0&&l1)overlap++;
        const unsigned next=button_light_level(LIGHT_RAINBOW,t+1,2);
        assert(!(l0==0 && next==2) && !(l0==2 && next==0));
    }
    assert(overlap);
    unsigned pastel_white=0,pastel_pink=0;
    for(unsigned mode=LIGHT_PASTEL;mode<=LIGHT_SCROLL;mode++){
        unsigned min[20]={0},max[20]={0};
        for(unsigned t=0;t<320;t++)for(unsigned key=0;key<BUTTON_LIGHT_COUNT;key++){
            unsigned level=button_light_level(mode,t,key);
            unsigned color=button_light_value(mode,t,key,0);
            assert(level<=2u);
            if(!level)min[key]++;
            if(level==2u)max[key]++;
            if(!button_lights[key].bicolor)assert(color==(level==2u?8u:level));
            else if(mode==LIGHT_PASTEL){
                assert(color==level || color==4u*level);
                if(level && color==level)pastel_white++;
                if(level && color==4u*level)pastel_pink++;
            } else if(mode==LIGHT_FIRE) {
                unsigned row=key/4u;
                assert(color==level*(row==0u?3u:row<=2u?4u:1u));
            }
            else if(mode==LIGHT_COMET || mode==LIGHT_STARS){
                assert(color==level);
                assert(button_light_value(mode,t,key,1)==3u*level);
                assert(button_light_value(mode,t,key,2)==0);
            }
            if(mode==LIGHT_FIRE) {
                if(key<4)assert(level==2);
                if(key==7)assert(level==1);
                if(key==12 || key==15 || key>=18)assert(level==0);
                if(key==13 || key==14)assert(level<=1);
                if(key==16 || key==17)assert(level>0);
            }
        }
        if(mode!=LIGHT_FIRE)for(unsigned key=0;key<BUTTON_LIGHT_COUNT;key++)assert(min[key] && max[key]);
    }
    assert(pastel_white && pastel_pink);
    unsigned pink=0,white=0;
    for(unsigned t=12;t<130;t++)for(unsigned key=0;key<16;key++){
        unsigned level=button_light_level(LIGHT_SCROLL,t,key);
        if(!level || !button_lights[key].bicolor)continue;
        if(t<78){assert(button_light_value(LIGHT_SCROLL,t,key,1)==4u*level);pink++;}
        else{assert(button_light_value(LIGHT_SCROLL,t,key,1)==3u*level);white++;}
    }
    assert(pink && white);
    for(unsigned t=0;t<200;t++) {
        unsigned lit=0;
        for(unsigned k=16;k<20;k++)lit+=button_light_level(LIGHT_SCROLL,t,k)>0;
        assert(lit<=2);
    }
    assert(LIGHT_COMET+1==LIGHT_STARS && LIGHT_STARS+1==LIGHT_FIRE);
    assert(LIGHT_FIRE+1==LIGHT_SCROLL && LIGHT_SCROLL+1==LIGHT_OFF);
    unsigned bright_twinkle=0,dark_twinkle=0,ember=0,empty=0,warm=0,mint=0;
    for(unsigned frame=0;frame<128;frame++) for(unsigned pad=0;pad<16;pad++){
        const struct pad_rgb star=pad_light_pixel(LIGHT_STARS,frame,pad);
        const struct pad_rgb fire=pad_light_pixel(LIGHT_FIRE,frame,pad);
        assert(star.r<=63 && star.g<=63 && star.b<=63);
        if(star.r>20 && star.r>star.g && star.g>star.b)warm++;
        if(star.g>20 && star.g>star.b && star.b>star.r)mint++;
        assert(fire.r>=fire.g && fire.g>=fire.b && fire.r<=63);
        if(star.b>25)bright_twinkle++;
        if(star.b==2)dark_twinkle++;
        if(pad<4)assert(fire.r>=50);
        if(pad>=12){if(fire.r)ember++;else empty++;}
    }
    assert(bright_twinkle && dark_twinkle && ember && empty && warm && mint);
    l.mode=LIGHT_OFF;pad_lights_build(&l);
    for(unsigned key=0;key<BUTTON_LIGHT_COUNT;key++)assert(!l.bytes[194+key*3]);
    for(unsigned p=0;p<16;p++){
        assert(!l.bytes[p*12+8] && !l.bytes[p*12+9] && !l.bytes[p*12+10]);
    }
    for(unsigned bank=0;bank<3;bank++){
        l.next=UINT64_MAX;pad_lights_set_bank(&l,bank);assert(l.next==0);
        pad_lights_build(&l);
        for(unsigned i=0;i<3;i++){
            unsigned o=192+(BUTTON_LIGHT_COUNT+i)*3;
            assert(l.bytes[o]==0xb0 && l.bytes[o+1]==57u+i);
            assert(l.bytes[o+2]==(i==bank?8u:0u));
        }
    }
    int fds[2];assert(!pipe(fds));
    pad_lights_set_bank(&l,2);
    pad_lights_off(fds[1],&l);
    unsigned char received[PAD_LIGHT_FRAME];
    /* The previously queued frame must finish before the cleanup frame. */
    assert(read(fds[0],received,sizeof received)==sizeof received);
    assert(received[194+(BUTTON_LIGHT_COUNT+2)*3]==8);
    assert(read(fds[0],received,sizeof received)==sizeof received);
    for(unsigned key=0;key<BUTTON_LIGHT_COUNT;key++){
        unsigned offset=192+key*3;
        assert(received[offset]==0xb0 && received[offset+1]==expected_cc[key] && !received[offset+2]);
    }
    for(unsigned i=0;i<3;i++)assert(!received[194+(BUTTON_LIGHT_COUNT+i)*3]);
    assert(!received[FADER_LIGHT_OFFSET+8] && !received[FADER_LIGHT_OFFSET+9] && !received[FADER_LIGHT_OFFSET+10]);
    assert(l.next==UINT64_MAX);close(fds[0]);close(fds[1]);
}

int main(void)
{
    struct parser p = {0};
    assert(!feed(&p, 0x90) && !feed(&p, 6) && !feed(&p, 0xf8));
    assert(feed(&p, 127) && p.msg[0] == 0x90 && p.msg[1] == 6 && p.msg[2] == 127);
    assert(!feed(&p, 36) && feed(&p, 127) && p.msg[1] == 36);
    assert(!feed(&p, 0xf0) && !feed(&p, 0x47) && !feed(&p, 0xf7));
    assert(!feed(&p, 7) && !feed(&p, 0xb0) && !feed(&p, 100));
    assert(feed(&p, 1) && p.msg[0] == 0xb0 && p.msg[1] == 100);
    assert(pad_index(37) == 0 && pad_index(53) == 15 && pad_index(6) < 0);
    unsigned char bytes[12];
    pad_color_msg(bytes, 15, 57, 20, 1);
    assert(bytes[0] == 0xf0 && bytes[4] == 0x65 && bytes[7] == 15);
    assert(bytes[8] == 57 && bytes[9] == 20 && bytes[10] == 1 && bytes[11] == 0xf7);
    test_pad_lights();
    puts("PASS: MIDI, RGB frames, comet path and orthogonal trail, panel animation and Off cleanup");
}
