/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_CHECK_LINUX_H
#define SAMPLETERM_CHECK_LINUX_H
#include <arpa/inet.h>
#include <dirent.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <linux/input.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <math.h>
#include <limits.h>


static int check_line(const char *path,char *buf,size_t size) {
    FILE *f=fopen(path,"r");
    if(!f)return 0;
    int ok=fgets(buf,(int)size,f)!=NULL;
    fclose(f);
    if(ok)buf[strcspn(buf,"\r\n")]=0;
    return ok;
}
#include "check_usb.h"
/* Only take ownership of an input node dedicated to KEY_POWER.
 * The grab is released by close(), including on process termination.
 * If absent/busy, leave the original power behavior unchanged. */
static int check_power_open(int *grabbed) {
    *grabbed=0;
    for(unsigned i=0;i<64;i++) {
        char path[48],name[128]={0};unsigned char keys[(KEY_MAX+8)/8]={0};
        snprintf(path,sizeof path,"/dev/input/event%u",i);
        int fd=open(path,O_RDONLY|O_NONBLOCK|O_CLOEXEC);
        if(fd<0)continue;
        if(ioctl(fd,EVIOCGNAME(sizeof name-1),name)>0 &&
           (strstr(name,"gpio-keys") || strstr(name,"pwrkey") || strstr(name,"pmic") || !strcmp(name,"Power Button")) &&
           ioctl(fd,EVIOCGBIT(EV_KEY,sizeof keys),keys)>0 && (keys[KEY_POWER/8]&(1u<<(KEY_POWER%8)))) {
            keys[KEY_POWER/8]&=(unsigned char)~(1u<<(KEY_POWER%8));
            unsigned char types[(EV_MAX+8)/8]={0};
            int dedicated=ioctl(fd,EVIOCGBIT(0,sizeof types),types)>0;
            for(unsigned k=0;k<sizeof keys;k++)if(keys[k])dedicated=0;
            for(unsigned k=0;k<=EV_MAX;k++)
                if(k!=EV_SYN && k!=EV_KEY && k!=EV_MSC && k!=EV_REP && (types[k/8]&(1u<<(k%8))))dedicated=0;
            if(dedicated && ioctl(fd,EVIOCGRAB,1)==0)*grabbed=1;
            return fd;
        }
        close(fd);
    }
    return -1;
}
#include "check_audio.h"
#endif
