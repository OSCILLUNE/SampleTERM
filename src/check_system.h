/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_CHECK_SYSTEM_H
#define SAMPLETERM_CHECK_SYSTEM_H

#include <limits.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include "quick_diag.h"

enum { CHECK_SYS_ROWS=6, CHECK_SYS_COLS=48 };

struct check_sys_mount {
    char filesystem[24];
};

/* mountinfo encodes space, tab, newline and the backslash as octal escapes. */
static inline int check_sys_path_eq(const char *encoded,const char *path) {
    for(;*encoded && *path;path++) {
        unsigned char c=(unsigned char)*encoded++;
        if(c=='\\' && encoded[0]>='0' && encoded[0]<='3' &&
           encoded[1]>='0' && encoded[1]<='7' && encoded[2]>='0' && encoded[2]<='7') {
            c=(unsigned char)((encoded[0]-'0')*64+(encoded[1]-'0')*8+encoded[2]-'0');
            encoded+=3;
        }
        if(c!=(unsigned char)*path)return 0;
    }
    return !*encoded && !*path;
}

static inline int check_sys_mount_row(char *line,const char *path,struct check_sys_mount *out) {
    char *sep=strstr(line," - ");
    if(!sep)return 0;
    *sep=0;
    char *cursor=line;
    for(unsigned i=0;i<4;i++) {
        cursor=strchr(cursor,' ');
        if(!cursor)return 0;
        cursor++;
    }
    char *space=strchr(cursor,' ');
    if(!space)return 0;
    *space=0;
    if(!check_sys_path_eq(cursor,path))return 0;
    return sscanf(sep+3,"%23s",out->filesystem)==1;
}

/* Return 1 for an exact mount, 0 for no exact mount, -1 if mountinfo could not be read. */
static inline int check_sys_mount(const char *path,struct check_sys_mount *out) {
    FILE *f=fopen("/proc/self/mountinfo","r");
    if(!f)return -1;
    char line[8192];
    int found=0;
    while(fgets(line,sizeof line,f)) {
        if(!strchr(line,'\n') && !feof(f)) {
            int c;while((c=fgetc(f))!=EOF && c!='\n'){}
            continue;
        }
        if(check_sys_mount_row(line,path,out))found=1;
    }
    if(ferror(f) && !found)found=-1;
    fclose(f);
    return found;
}

static inline unsigned long long check_sys_mib(unsigned long long blocks,unsigned long long size) {
    if(!size)return 0;
    if(blocks>ULLONG_MAX/size)return ULLONG_MAX/1048576;
    return blocks*size/1048576;
}

static inline int check_sys_capacity(const char *path,struct statvfs *s,unsigned long long *used,
                                     unsigned long long *avail,unsigned long long *total) {
    if(statvfs(path,s)<0 || s->f_bfree>s->f_blocks)return 0;
    unsigned long long size=s->f_frsize?s->f_frsize:s->f_bsize;
    if(!size)return 0;
    *total=check_sys_mib(s->f_blocks,size);
    *used=check_sys_mib(s->f_blocks-s->f_bfree,size);
    *avail=check_sys_mib(s->f_bavail,size);
    return 1;
}

static inline void check_sys_local_capacity(char row[48],char detail[48],const char *name,const char *path) {
    struct check_sys_mount mount={0};
    struct statvfs s;unsigned long long used,avail,total;
    const int mounted=check_sys_mount(path,&mount);
    if(mounted==1 && check_sys_capacity(path,&s,&used,&avail,&total)) {
        snprintf(row,48,"%s  %llu/%llu MiB used",name,used,total);
        snprintf(detail,48,"  %llu MiB free  %.14s  %s",avail,mount.filesystem,s.f_flag&ST_RDONLY?"RO":"RW");
    } else {
        const char *why=mounted==1?"usage unavailable":mounted==0?"not separately mounted":"mount info unavailable";
        snprintf(row,48,"%s: %s",name,why);
    }
}

static inline void check_storage(unsigned page,const char *card,char rows[6][48]) {
    memset(rows,0,6*48);
    struct check_sys_mount mount={0};
    if(page) {
        if(!card || !*card) {
            snprintf(rows[0],48,"No verified SD card mounted.");
            return;
        }
        const int mounted=check_sys_mount(card,&mount);
        if(mounted<=0) {
            snprintf(rows[0],48,mounted<0?"SD mount information unavailable.":"No exact SD mount found.");
            return;
        }
        const char *name=strrchr(card,'/');
        char label[35];
        if(name)name++;else name=card;
        unsigned i=0;
        for(;i<sizeof label-1 && name[i];i++)
            label[i]=name[i]>=32 && name[i]<127?name[i]:'?';
        label[i]=0;
        snprintf(rows[0],48,"Mount name: %s",label);
        snprintf(rows[1],48,"File system: %.23s",mount.filesystem);
        struct statvfs s;unsigned long long used,avail,total;
        if(check_sys_capacity(card,&s,&used,&avail,&total)) {
            snprintf(rows[2],48,"Used: %llu/%llu MiB",used,total);
            snprintf(rows[3],48,"Available: %llu MiB",avail);
            snprintf(rows[4],48,"Mode: %s",s.f_flag&ST_RDONLY?"read only (RO)":"read/write (RW)");
        } else snprintf(rows[2],48,"Card usage unavailable.");
        return;
    }
    check_sys_local_capacity(rows[0],rows[1],"/","/");
    check_sys_local_capacity(rows[2],rows[3],"/data","/data");
    check_sys_local_capacity(rows[4],rows[5],"/boot","/boot");
}

/* Read the documented os-release field as data; never source the file. */
static inline void check_sys_os_value(char value[44],const char *raw) {
    const char quote=(*raw=='"' || *raw==39)?*raw++:0;
    unsigned n=0;
    while(*raw && *raw!='\n' && *raw!='\r' && n<43) {
        char c=*raw++;
        if(quote && c==quote)break;
        if(c==92 && quote!=39 && (*raw==92 || *raw=='"' || *raw==39 ||
            (quote=='"' && (*raw=='$' || *raw=='`'))))c=*raw++;
        value[n++]=c>=32 && c<127?c:'?';
    }
    value[n]=0;
}
static inline int check_sys_os_name(char value[44]) {
    FILE *f=fopen("/etc/os-release","r");
    if(!f)f=fopen("/usr/lib/os-release","r");
    if(!f)return 0;
    char line[256];
    value[0]=0;
    while(fgets(line,sizeof line,f)) {
        if(!strncmp(line,"PRETTY_NAME=",12)) {
            char pretty[44];
            check_sys_os_value(pretty,line+12);
            if(pretty[0]){strcpy(value,pretty);break;}
        } else if(!*value && !strncmp(line,"NAME=",5))check_sys_os_value(value,line+5);
    }
    fclose(f);
    return *value!=0;
}

static inline void check_system(unsigned page,const char *card,char rows[6][48]) {
    (void)page;(void)card;
    memset(rows,0,6*48);
    struct diag_system d;
    diag_read_system(&d);
    snprintf(rows[0],48,"FW 1.4.0.8  BUILD %s",d.build[0]?d.build:"--");
    if(d.have_uptime)
        snprintf(rows[1],48,"Uptime: %llud %02lluh %02llum %02llus",
            d.uptime/86400,(d.uptime/3600)%24,(d.uptime/60)%60,d.uptime%60);
    else snprintf(rows[1],48,"Uptime: unavailable");
    if(d.have_load)snprintf(rows[2],48,"Load 1/5/15m: %.7s / %.7s / %.7s",d.load[0],d.load[1],d.load[2]);
    else snprintf(rows[2],48,"Load: unavailable");
    if(d.have_mem) {
        unsigned long long used=d.mem_total_mib-d.mem_avail_mib;
        unsigned percent=d.mem_total_mib?(unsigned)(used*100/d.mem_total_mib):0;
        snprintf(rows[3],48,"RAM: %llu/%llu MiB used (%u%%)",used,d.mem_total_mib,percent);
    } else snprintf(rows[3],48,"RAM: unavailable");
    struct utsname kernel;
    const int have_kernel=uname(&kernel)==0;
    if(have_kernel)snprintf(rows[4],48,"Kernel: %.24s (%.12s)",kernel.release,kernel.machine);
    else snprintf(rows[4],48,"Kernel: unavailable");
    char os[44];
    if(check_sys_os_name(os))snprintf(rows[5],48,"OS: %.43s",os);
    else snprintf(rows[5],48,"OS: %.43s",have_kernel?kernel.sysname:"unavailable");
}
#endif
