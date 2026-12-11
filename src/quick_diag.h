/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_QUICK_DIAG_H
#define SAMPLETERM_QUICK_DIAG_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { DIAG_RAPID_MS=80, DIAG_COUNTER_MAX=9999 };
struct diag_pad {
    uint64_t last_hit;
    unsigned velocity, hits, rapid;
};
struct diag_pads {
    struct diag_pad pad[16];
    unsigned last, rapid_total;
};
static inline void diag_pad_hit(struct diag_pads *p,unsigned pad,unsigned velocity,uint64_t now) {
    if(pad>=16 || velocity==0 || velocity>127)return;
    struct diag_pad *one=&p->pad[pad];
    if(one->hits && now>=one->last_hit && now-one->last_hit<=DIAG_RAPID_MS) {
        if(one->rapid<DIAG_COUNTER_MAX)one->rapid++;
        if(p->rapid_total<DIAG_COUNTER_MAX)p->rapid_total++;
    }
    one->last_hit=now;
    one->velocity=velocity;
    if(one->hits<DIAG_COUNTER_MAX)one->hits++;
    p->last=pad+1;
}

struct diag_system {
    unsigned have_uptime, have_load, have_mem;
    unsigned long long uptime, mem_total_mib, mem_avail_mib;
    char load[3][16], build[24];
};

/* Process a bounded line; no commands, networking, or writes from diagnostics. */
static inline void diag_mem_line(const char *line,unsigned long long *total,unsigned long long *avail) {
    unsigned long long n;
    if(sscanf(line,"MemTotal: %llu kB",&n)==1)*total=n;
    else if(sscanf(line,"MemAvailable: %llu kB",&n)==1)*avail=n;
}
static inline void diag_read_system(struct diag_system *d) {
    *d=(struct diag_system){0};
    FILE *f=fopen("/proc/uptime","r");
    if(f) {
        d->have_uptime=fscanf(f,"%llu",&d->uptime)==1;
        fclose(f);
    }
    f=fopen("/proc/loadavg","r");
    if(f) {
        d->have_load=fscanf(f,"%15[0-9.] %15[0-9.] %15[0-9.]",d->load[0],d->load[1],d->load[2])==3;
        fclose(f);
    }
    f=fopen("/proc/meminfo","r");
    if(f) {
        char line[160];
        unsigned long long total=0,avail=UINT64_MAX;
        while(fgets(line,sizeof line,f))diag_mem_line(line,&total,&avail);
        fclose(f);
        if(total && avail<=total) {
            d->have_mem=1;d->mem_total_mib=total/1024;d->mem_avail_mib=avail/1024;
        }
    }
    f=fopen("/etc/version","r");
    if(f) {
        if(fscanf(f,"%23[0-9]",d->build)!=1)d->build[0]=0;
        fclose(f);
    }
}
#endif
