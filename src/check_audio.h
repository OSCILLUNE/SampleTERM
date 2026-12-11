/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_CHECK_AUDIO_H
#define SAMPLETERM_CHECK_AUDIO_H
#include <sys/prctl.h>

/*
 * AC50 hardware and live PCM parameters:
 * https://github.com/gospodindilly-ops/mpc-sample-lab/blob/main/docs/audio-display.en.md
 * The stock ALSA card number can change. Identify analog I2S independently
 * of USB audio and of the emulator's similarly named virtual I2S card.
 */
enum check_pcm_route { CHECK_ROUTE_NONE, CHECK_ROUTE_ANALOG, CHECK_ROUTE_QA };
enum check_pcm_result { CHECK_PCM_OPEN=2, CHECK_PCM_PARAMS, CHECK_PCM_STREAM, CHECK_PCM_BUSY, CHECK_MIC_ROUTE=6, CHECK_MIC_SILENT=7, CHECK_MIC_RESTORE=8 };

static int check_platform_audio_card(void) {
    char link[128];
    const ssize_t len=readlink("/dev/snd/by-path/platform-sound",link,sizeof link-1);
    if(len<=0 || len==(ssize_t)(sizeof link-1))return -1;
    link[len]=0;
    const char *leaf=strrchr(link,'/');
    int number=-1,n=0;
    if(sscanf(leaf?leaf+1:link,"controlC%d%n",&number,&n)!=1 ||
       (leaf?leaf+1:link)[n]!='\0' || number<0)return -1;
    return number;
}
static enum check_pcm_route check_pcm_path(char path[48]) {
    const int platform=check_platform_audio_card();
    FILE *f=fopen("/proc/asound/pcm","r");
    unsigned analog=0,qa=0,analog_card=0,qa_card=0;
    if(!f){errno=ENODEV;return CHECK_ROUTE_NONE;}
    char line[256];
    while(fgets(line,sizeof line,f)) {
        unsigned c,d;
        if(!strcasestr(line,"playback") || sscanf(line,"%u-%u:",&c,&d)!=2 ||
           d!=0 || c>INT_MAX)continue;
        if(strcasestr(line,"Loopback PCM")) {qa++;qa_card=c;continue;}
        char id_path[48],id[32]={0};
        snprintf(id_path,sizeof id_path,"/proc/asound/card%u/id",c);
        (void)check_line(id_path,id,sizeof id);
        if((int)c==platform || !strcmp(id,"I2S") || strcasestr(line,"ak4558")) {
            analog++;analog_card=c;
        }
    }
    fclose(f);
    if(analog==1 || (!analog && qa==1)) {
        snprintf(path,48,"/dev/snd/pcmC%uD0p",analog?analog_card:qa_card);
        return analog?CHECK_ROUTE_ANALOG:CHECK_ROUTE_QA;
    }
    errno=analog>1 || qa>1?EEXIST:ENODEV;
    return CHECK_ROUTE_NONE;
}
static const char *check_audio_device_label(void) {
    char path[48];
    switch(check_pcm_path(path)) {
    case CHECK_ROUTE_ANALOG:return "Analog: I2S / AK4558";
    case CHECK_ROUTE_QA:return "QA loopback (not analog)";
    default:return "Onboard audio output not identified";
    }
}
static void check_pcm_interval(struct snd_pcm_hw_params *p,unsigned id,unsigned low,unsigned high) {
    p->intervals[id-SNDRV_PCM_HW_PARAM_FIRST_INTERVAL]=(struct snd_interval){.min=low,.max=high,.integer=1};
}
static int check_pcm_config(int fd,unsigned rate,unsigned format,unsigned channels,
                            unsigned period_min,unsigned period_max,unsigned buffer_min,unsigned buffer_max) {
    struct snd_pcm_hw_params hw={0};
    for(unsigned i=0;i<sizeof hw.intervals/sizeof hw.intervals[0];i++)hw.intervals[i].max=UINT_MAX;
    for(unsigned i=0;i<sizeof hw.masks/sizeof hw.masks[0];i++)
        memset(hw.masks[i].bits,0xff,sizeof hw.masks[i].bits);
    unsigned bits[3]={SNDRV_PCM_ACCESS_RW_INTERLEAVED,format,SNDRV_PCM_SUBFORMAT_STD};
    for(unsigned i=0;i<3;i++) {
        memset(hw.masks[i].bits,0,sizeof hw.masks[i].bits);
        hw.masks[i].bits[bits[i]/32]=1u<<(bits[i]%32);
    }
    hw.rmask=UINT_MAX;
    check_pcm_interval(&hw,SNDRV_PCM_HW_PARAM_RATE,rate,rate);
    check_pcm_interval(&hw,SNDRV_PCM_HW_PARAM_CHANNELS,channels,channels);
    check_pcm_interval(&hw,SNDRV_PCM_HW_PARAM_PERIOD_SIZE,period_min,period_max);
    check_pcm_interval(&hw,SNDRV_PCM_HW_PARAM_BUFFER_SIZE,buffer_min,buffer_max);
    if(ioctl(fd,SNDRV_PCM_IOCTL_HW_PARAMS,&hw)<0)return 0;
    snd_pcm_uframes_t buffer=hw.intervals[SNDRV_PCM_HW_PARAM_BUFFER_SIZE-SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].min;
    snd_pcm_uframes_t period=hw.intervals[SNDRV_PCM_HW_PARAM_PERIOD_SIZE-SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].min;
    snd_pcm_uframes_t boundary=buffer;
    if(!period || buffer<=period)return 0;
    while(boundary<=LONG_MAX/2-buffer)boundary*=2;
    struct snd_pcm_sw_params sw={.period_step=1,.avail_min=period,.xfer_align=1,
        .start_threshold=buffer-period,.stop_threshold=buffer,.boundary=boundary};
    return ioctl(fd,SNDRV_PCM_IOCTL_SW_PARAMS,&sw)==0 && ioctl(fd,SNDRV_PCM_IOCTL_PREPARE)==0;
}
static int check_pcm_open(const char *path) {
    int fd=open(path,O_RDWR|O_CLOEXEC|O_NONBLOCK);
    if(fd<0)return -1;
    const int mode=fcntl(fd,F_GETFL);
    if(mode<0 || fcntl(fd,F_SETFL,mode&~O_NONBLOCK)<0) {
        const int error=errno;
        close(fd);errno=error;return -1;
    }
    return fd;
}
static int check_pcm_play(const char *path,enum check_pcm_route route) {
    static const unsigned formats[]={SNDRV_PCM_FORMAT_S16_LE,SNDRV_PCM_FORMAT_S32_LE};
    static const unsigned rates[]={44100,48000};
    static const unsigned channel_counts[]={2,4,6};
    int fd=-1,wide=0;unsigned rate=0,channels=0;
    if(route==CHECK_ROUTE_ANALOG) {
        fd=check_pcm_open(path);
        if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
        /* Match known AC50 hardware; the old 1024-frame minimum excluded its stock buffer. */
        if(!check_pcm_config(fd,44100,SNDRV_PCM_FORMAT_S32_LE,2,128,128,384,384)) {
            close(fd);fd=check_pcm_open(path);
            if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
            if(!check_pcm_config(fd,44100,SNDRV_PCM_FORMAT_S32_LE,2,128,512,384,4096)){
                close(fd);return CHECK_PCM_PARAMS;
            }
        }
        wide=1;rate=44100;channels=2;
    } else {
        for(unsigned c=0;c<3 && fd<0;c++)for(unsigned r=0;r<2 && fd<0;r++)for(unsigned f=0;f<2;f++) {
            fd=check_pcm_open(path);
            if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
            if(check_pcm_config(fd,rates[r],formats[f],channel_counts[c],64,4096,1024,32768)){
                wide=(int)f;rate=rates[r];channels=channel_counts[c];break;
            }
            close(fd);fd=-1;
        }
        if(fd<0)return CHECK_PCM_PARAMS;
    }
    int16_t block16[256*6];
    int32_t block32[256*6];
    /* The analog mute relay/gate needs ~1 s after the PCM stream begins. */
    const unsigned warm=route==CHECK_ROUTE_ANALOG?rate*13/10:0;
    const unsigned frames=warm+rate*11/10, tone=rate*3/10, fade=rate/100;
    for(unsigned t=0;t<frames;) {
        const unsigned block=route==CHECK_ROUTE_ANALOG?128:256;
        const unsigned n=frames-t<block?frames-t:block;
        for(unsigned j=0;j<n;j++,t++) {
            unsigned side=0;
            int16_t wave=0;
            if(t>=warm) {
                unsigned pos=t-warm;
                side=pos>=rate*6/10;
                if(side)pos-=rate*6/10;
                if(pos<tone) {
                    const double gain=pos<fade?(double)pos/fade:
                        pos>=tone-fade?(double)(tone-pos)/fade:1.0;
                    wave=(int16_t)(950.0*gain*sin((side?660.0:440.0)*6.283185307*pos/rate));
                }
            }
            for(unsigned c=0;c<channels;c++) {
                block16[j*channels+c]=c==side?wave:0;
                block32[j*channels+c]=(int32_t)block16[j*channels+c]*65536;
            }
        }
        for(unsigned sent=0;sent<n;) {
            struct snd_xferi x={.buf=wide?(void*)(block32+sent*channels):(void*)(block16+sent*channels),.frames=n-sent};
            if(ioctl(fd,SNDRV_PCM_IOCTL_WRITEI_FRAMES,&x)<0 || x.result<=0 || (unsigned long)x.result>n-sent) {
                close(fd);return CHECK_PCM_STREAM;
            }
            sent+=(unsigned)x.result;
        }
    }
    const int ok=ioctl(fd,SNDRV_PCM_IOCTL_DRAIN)==0;
    close(fd);
    return ok?0:CHECK_PCM_STREAM;
}
static pid_t check_audio_start(void) {
    char path[48];
    const enum check_pcm_route route=check_pcm_path(path);
    if(route==CHECK_ROUTE_NONE)return -1;
    pid_t pid=fork();
    if(pid!=0)return pid;
    _exit(check_pcm_play(path,route));
}

/* Exclusive runtime routing on the documented AC50 DAPM switches.
 * Each control is read, locked and snapshotted before the child can write.
 * Linux ALSA's control locks are tied to the inherited open file description.
 * Both the child and its parent can restore the snapshot after cancellation. */
enum check_input_source { CHECK_INPUT_MIC, CHECK_INPUT_REAR, CHECK_INPUT_REAR_L,
                          CHECK_INPUT_REAR_R, CHECK_INPUT_COUNT };
static struct {
    int fd;
    struct snd_ctl_elem_id ids[2];
    long original[2];
} check_input_route={.fd=-1};
static volatile sig_atomic_t check_input_canceled;
static void check_input_cancel(int sig) {(void)sig;check_input_canceled=1;}

static int check_input_get(int fd,struct snd_ctl_elem_id id,long *level) {
    struct snd_ctl_elem_value value={.id=id};
    int rc;
    do {rc=ioctl(fd,SNDRV_CTL_IOCTL_ELEM_READ,&value);} while(rc<0 && errno==EINTR);
    if(rc<0 || (value.value.integer.value[0]!=0 && value.value.integer.value[0]!=1))return 0;
    *level=value.value.integer.value[0];
    return 1;
}
static int check_input_set(int fd,struct snd_ctl_elem_id id,long desired) {
    long old;
    if(!check_input_get(fd,id,&old))return 0;
    if(old==desired)return 1;
    struct snd_ctl_elem_value value={.id=id};
    value.value.integer.value[0]=desired;
    int rc;
    do {rc=ioctl(fd,SNDRV_CTL_IOCTL_ELEM_WRITE,&value);} while(rc<0 && errno==EINTR);
    return rc>=0 && check_input_get(fd,id,&old) && old==desired;
}
static int check_input_snapshot(unsigned card) {
    static const char *names[]={"Builtin Microphone Switch","TRS Switch"};
    if(check_input_route.fd>=0){errno=EBUSY;return 0;}
    char path[48];
    snprintf(path,sizeof path,"/dev/snd/controlC%u",card);
    const int fd=open(path,O_RDWR|O_CLOEXEC|O_NONBLOCK);
    if(fd<0) {errno=ENODATA;return 0;}
    for(unsigned i=0;i<2;i++) {
        struct snd_ctl_elem_info info={0};
        info.id.iface=SNDRV_CTL_ELEM_IFACE_MIXER;
        snprintf((char *)info.id.name,sizeof info.id.name,"%s",names[i]);
        if(ioctl(fd,SNDRV_CTL_IOCTL_ELEM_INFO,&info)<0 ||
           info.type!=SNDRV_CTL_ELEM_TYPE_BOOLEAN || info.count!=1 ||
           !(info.access&SNDRV_CTL_ELEM_ACCESS_READ) || !(info.access&SNDRV_CTL_ELEM_ACCESS_WRITE)) {
            close(fd);errno=ENODATA;return 0;
        }
        check_input_route.ids[i]=info.id;
        if(ioctl(fd,SNDRV_CTL_IOCTL_ELEM_LOCK,&check_input_route.ids[i])<0) {
            const int error=errno;
            close(fd);errno=error==EBUSY?EBUSY:ENODATA;return 0;
        }
    }
    for(unsigned i=0;i<2;i++)if(!check_input_get(fd,check_input_route.ids[i],&check_input_route.original[i])){
        close(fd);errno=ENODATA;return 0;
    }
    /* Reject a nonexclusive starting state rather than attempting to restore both enabled. */
    if(check_input_route.original[0] && check_input_route.original[1]) {
        close(fd);errno=ENODATA;return 0;
    }
    check_input_route.fd=fd;
    return 1;
}
static int check_input_apply(unsigned enabled) {
    const int fd=check_input_route.fd;
    return !check_input_canceled && check_input_set(fd,check_input_route.ids[1u-enabled],0) &&
           !check_input_canceled && check_input_set(fd,check_input_route.ids[enabled],1);
}
static int check_input_restore(void) {
    const int fd=check_input_route.fd;
    if(fd<0)return 1;
    /* Disable the non-original route first so two inputs never overlap. */
    for(unsigned i=0;i<2;i++)if(!check_input_route.original[i] &&
       !check_input_set(fd,check_input_route.ids[i],0))return 0;
    for(unsigned i=0;i<2;i++)if(check_input_route.original[i] &&
       !check_input_set(fd,check_input_route.ids[i],1))return 0;
    return 1;
}
static int check_input_finish(void) {
    const int fd=check_input_route.fd;
    if(fd<0)return 0;
    const int restored=check_input_restore();
    close(fd);check_input_route.fd=-1;
    return restored?0:-1;
}

enum { MIC_RATE=44100, MIC_FRAMES=2*MIC_RATE, MIC_WARM=MIC_RATE/4,
       MIC_OUT_WARM=13*MIC_RATE/10, MIC_OUT_TAIL=MIC_RATE/10 };
static int check_mic_read(int fd,int32_t *dst,unsigned frames) {
    for(unsigned total=0;total<frames;) {
        const unsigned n=frames-total>128?128:frames-total;
        if(check_input_canceled)return 0;
        struct snd_xferi x={.buf=dst+2*total,.frames=n};
        if(ioctl(fd,SNDRV_PCM_IOCTL_READI_FRAMES,&x)<0) {
            if(errno==EINTR)continue;
            return 0;
        }
        if(x.result<=0 || (unsigned long)x.result>n)return 0;
        total+=(unsigned)x.result;
    }
    return 1;
}
static int check_mic_write(int fd,int32_t *src,unsigned frames) {
    for(unsigned total=0;total<frames;) {
        if(check_input_canceled)return 0;
        struct snd_xferi x={.buf=src+2*total,.frames=frames-total};
        if(ioctl(fd,SNDRV_PCM_IOCTL_WRITEI_FRAMES,&x)<0) {
            if(errno==EINTR)continue;
            return 0;
        }
        if(x.result<=0 || (unsigned long)x.result>frames-total)return 0;
        total+=(unsigned)x.result;
    }
    return 1;
}
static int64_t check_mic_abs(int64_t x) {return x<0?-x:x;}
static int check_input_levels(const int32_t *clip,enum check_input_source source,int64_t center[2],
                              unsigned map[2],double *gain) {
    int64_t dc[2]={0,0},peak[2]={0,0};
    for(unsigned i=0;i<MIC_FRAMES;i++)
        for(unsigned c=0;c<2;c++)dc[c]+=clip[i*2+c];
    for(unsigned c=0;c<2;c++)dc[c]/=MIC_FRAMES;
    for(unsigned i=0;i<MIC_FRAMES;i++)
        for(unsigned c=0;c<2;c++) {
            const int64_t sample=check_mic_abs((int64_t)clip[i*2+c]-dc[c]);
            if(sample>peak[c])peak[c]=sample;
        }
    const unsigned strongest=peak[1]>peak[0];
    if(source==CHECK_INPUT_REAR) {
        map[0]=0;map[1]=1; /* Preserve stereo line-in and its balance. */
    } else {
        const unsigned side=source==CHECK_INPUT_REAR_L?0:
                            source==CHECK_INPUT_REAR_R?1:strongest;
        map[0]=map[1]=side;
    }
    const int64_t max=peak[map[0]]>peak[map[1]]?peak[map[0]]:peak[map[1]];
    if(max<UINT32_C(150000))return 0;
    center[0]=dc[map[0]];center[1]=dc[map[1]];
    *gain=fmin(4.0,120000000.0/max); /* Maximum playback peak about -25 dBFS. */
    return 1;
}
static int check_mic_take(unsigned card,const char *out_path,enum check_input_source source) {
    /* Fixed-duration voice clip in this nondumpable child only: no files, no live monitoring. */
    static int32_t clip[MIC_FRAMES*2];
    int32_t block[128*2];
    char path[48];
    snprintf(path,sizeof path,"/dev/snd/pcmC%uD0c",card);
    int fd=check_pcm_open(path);
    if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
    /* Prefer a larger buffer for UI-load tolerance, fall back to stock's 128 x 2. */
    if(!check_pcm_config(fd,MIC_RATE,SNDRV_PCM_FORMAT_S32_LE,2,128,256,512,4096)) {
        close(fd);fd=check_pcm_open(path);
        if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
        if(!check_pcm_config(fd,MIC_RATE,SNDRV_PCM_FORMAT_S32_LE,2,128,128,256,256)) {
            close(fd);return CHECK_PCM_PARAMS;
        }
    }
    int ok=ioctl(fd,SNDRV_PCM_IOCTL_START)==0;
    for(unsigned remaining=MIC_WARM;ok && remaining;) {
        const unsigned n=remaining>128?128:remaining;
        ok=check_mic_read(fd,block,n);
        remaining-=n;
    }
    if(ok)ok=check_mic_read(fd,clip,MIC_FRAMES);
    close(fd); /* Capture is closed before the first playback sample, preventing feedback. */
    if(!check_input_restore())return CHECK_MIC_RESTORE;
    if(!ok || check_input_canceled)return CHECK_PCM_STREAM;
    int64_t center[2];
    unsigned map[2];
    double gain;
    if(!check_input_levels(clip,source,center,map,&gain))return CHECK_MIC_SILENT;
    fd=check_pcm_open(out_path);
    if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
    if(!check_pcm_config(fd,MIC_RATE,SNDRV_PCM_FORMAT_S32_LE,2,128,256,512,4096)) {
        close(fd);fd=check_pcm_open(out_path);
        if(fd<0)return errno==EBUSY || errno==EAGAIN?CHECK_PCM_BUSY:CHECK_PCM_OPEN;
        if(!check_pcm_config(fd,MIC_RATE,SNDRV_PCM_FORMAT_S32_LE,2,128,128,384,384)) {
            close(fd);return CHECK_PCM_PARAMS;
        }
    }
    unsigned t=0;
    const unsigned frames=MIC_OUT_WARM+MIC_FRAMES+MIC_OUT_TAIL,fade=MIC_RATE/100;
    while(ok && t<frames) {
        const unsigned n=frames-t<128?frames-t:128;
        for(unsigned j=0;j<n;j++,t++)for(unsigned side=0;side<2;side++) {
            int32_t sample=0;
            if(t>=MIC_OUT_WARM && t<MIC_OUT_WARM+MIC_FRAMES) {
                const unsigned i=t-MIC_OUT_WARM;
                const double envelope=i<fade?(double)i/fade:
                    i>=MIC_FRAMES-fade?(double)(MIC_FRAMES-i)/fade:1.0;
                sample=(int32_t)(((int64_t)clip[i*2+map[side]]-center[side])*gain*envelope);
            }
            block[j*2+side]=sample;
        }
        ok=check_mic_write(fd,block,n);
    }
    if(ok)ok=ioctl(fd,SNDRV_PCM_IOCTL_DRAIN)==0;
    close(fd);
    return ok?0:CHECK_PCM_STREAM;
}
static pid_t check_input_start(enum check_input_source source) {
    char path[48];
    unsigned card;
    if((unsigned)source>=CHECK_INPUT_COUNT){errno=EINVAL;return -1;}
    const enum check_pcm_route route=check_pcm_path(path);
    if(route==CHECK_ROUTE_NONE)return -1;
    if(route!=CHECK_ROUTE_ANALOG){errno=ENOTSUP;return -1;}
    if(sscanf(path,"/dev/snd/pcmC%uD0p",&card)!=1){errno=ENODEV;return -1;}
    if(!check_input_snapshot(card))return -1;
    const pid_t parent=getpid();
    const pid_t pid=fork();
    if(pid<0){
        const int error=errno;
        close(check_input_route.fd);check_input_route.fd=-1;
        errno=error;return -1;
    }
    if(pid>0)return pid;
    check_input_canceled=0;
    struct sigaction action={.sa_handler=check_input_cancel};
    sigemptyset(&action.sa_mask);
    if(sigaction(SIGTERM,&action,NULL)<0 ||
       prctl(PR_SET_PDEATHSIG,(unsigned long)SIGTERM,0UL,0UL,0UL)<0 || getppid()!=parent ||
       prctl(PR_SET_DUMPABLE,0UL,0UL,0UL,0UL)<0)_exit(CHECK_PCM_OPEN);
    int rc=CHECK_MIC_ROUTE;
    if(check_input_apply(source==CHECK_INPUT_MIC?0:1))rc=check_mic_take(card,path,source);
    /* Second attempt also repairs any failure before capture opened. Parent retries after reap. */
    if(!check_input_restore())rc=CHECK_MIC_RESTORE;
    _exit(rc);
}
#endif
