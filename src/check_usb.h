/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_CHECK_USB_H
#define SAMPLETERM_CHECK_USB_H

/* Host tree and device-controller state describe opposite sides of USB. */
static int usb_attr(const char *base,const char *node,const char *field,char *out,size_t cap) {
    char p[PATH_MAX];
    const int n=snprintf(p,sizeof p,"%s/%s/%s",base,node,field);
    return n>=0 && n<(int)sizeof p && check_line(p,out,cap) && out[0];
}
static void usb_role(const char *sys,char out[48]) {
    const char *role=NULL;
    int mixed=0;
    for(unsigned typec=0;typec<2 && !role;typec++) {
        char base[PATH_MAX];
        snprintf(base,sizeof base,"%s/class/%s",sys,typec?"typec":"usb_role");
        DIR *d=opendir(base);
        if(!d)continue;
        for(struct dirent *e;(e=readdir(d));) {
            char v[80],*s=v;
            if(e->d_name[0]=='.' || !usb_attr(base,e->d_name,typec?"data_role":"role",v,sizeof v))continue;
            if(typec) {
                char *left=strchr(v,'['),*right=left?strchr(left,']'):NULL;
                if(left && right){s=left+1;*right=0;}
            }
            const char *r=!strcmp(s,"device")?"device":!strcmp(s,"host")?"host":!strcmp(s,"none")?"none":NULL;
            if(!r)continue;
            if(role && strcmp(role,r))mixed=1;
            role=r;
        }
        closedir(d);
    }
    snprintf(out,48,"ROLE (data): %s",mixed?"multiple":role?role:"not reported");
}
static void usb_hosts(const char *sys,char rows[6][48]) {
    char base[PATH_MAX];
    snprintf(base,sizeof base,"%s/bus/usb/devices",sys);
    DIR *d=opendir(base);
    if(!d){
        snprintf(rows[0],48,"HOST DEVICES: unavailable");
        snprintf(rows[1],48,"Host USB tree not exposed");
        return;
    }
    unsigned hubs=0,devices=0;
    char first[16]="";
    for(struct dirent *e;(e=readdir(d));) {
        char vid[16],pid[16];
        if(e->d_name[0]=='.' ||
           !usb_attr(base,e->d_name,"idVendor",vid,sizeof vid) ||
           !usb_attr(base,e->d_name,"idProduct",pid,sizeof pid))continue;
        const char *id=e->d_name;
        if(!strncmp(id,"usb",3) && id[3] && id[3+strspn(id+3,"0123456789")]==0){hubs++;continue;}
        if(!devices)snprintf(first,sizeof first,"%.4s:%.4s",vid,pid);
        devices++;
    }
    closedir(d);
    snprintf(rows[0],48,"HOST DEVICES: %u   ROOT HUBS: %u",devices,hubs);
    if(devices>1)snprintf(rows[1],48,"First device: %s (+%u more)",first,devices-1);
    else if(devices)snprintf(rows[1],48,"Device VID:PID: %s",first);
    else snprintf(rows[1],48,"No downstream device enumerated");
}
struct usb_udc { unsigned count; char id[256],state[32],speed[32],driver[64]; };
static unsigned usb_rank(const char *state) {
    if(!strcmp(state,"configured"))return 5;
    if(!strcmp(state,"addressed") || !strcmp(state,"suspended"))return 4;
    if(!strcmp(state,"default") || !strcmp(state,"powered") || !strcmp(state,"attached"))return 3;
    if(!strcmp(state,"not attached") || !strcmp(state,"not-attached"))return 1;
    return *state?2:0;
}
static void usb_udc_scan(const char *sys,struct usb_udc *u) {
    char base[PATH_MAX];
    snprintf(base,sizeof base,"%s/class/udc",sys);
    DIR *d=opendir(base);
    if(!d)return;
    unsigned best=0;
    for(struct dirent *e;(e=readdir(d));) {
        if(e->d_name[0]=='.')continue;
        char state[32]="",driver[64]="";
        usb_attr(base,e->d_name,"state",state,sizeof state);
        usb_attr(base,e->d_name,"function",driver,sizeof driver);
        unsigned rank=usb_rank(state)*2+(driver[0]!=0);
        if(!u->count || rank>best) {
            snprintf(u->id,sizeof u->id,"%s",e->d_name);
            snprintf(u->state,sizeof u->state,"%s",state);
            snprintf(u->driver,sizeof u->driver,"%s",driver);
            u->speed[0]=0;
            usb_attr(base,e->d_name,"current_speed",u->speed,sizeof u->speed);
            best=rank;
        }
        u->count++;
    }
    closedir(d);
}
struct usb_functions { unsigned count; char names[12][24]; };
static void usb_fn_add(struct usb_functions *f,const char *name) {
    char type[24];
    /* For FunctionFS, the instance differentiates e.g. ADB from MTP. */
    const size_t n=!strncmp(name,"ffs.",4)?strlen(name):strcspn(name,".");
    snprintf(type,sizeof type,"%.*s",(int)(n<sizeof type?n:sizeof type-1),name);
    if(!type[0])return;
    for(unsigned i=0;i<f->count;i++)if(!strcmp(type,f->names[i]))return;
    if(f->count<sizeof f->names/sizeof *f->names)strcpy(f->names[f->count++],type);
}
static void usb_fn_links(const char *configs,struct usb_functions *f) {
    DIR *d=opendir(configs);
    if(!d)return;
    for(struct dirent *conf;(conf=readdir(d));) {
        if(conf->d_name[0]=='.')continue;
        char p[PATH_MAX];
        if(snprintf(p,sizeof p,"%s/%s",configs,conf->d_name)>=(int)sizeof p)continue;
        DIR *links=opendir(p);
        if(!links)continue;
        for(struct dirent *e;(e=readdir(links));) {
            if(e->d_name[0]=='.')continue;
            char entry[PATH_MAX],target[PATH_MAX];
            if(snprintf(entry,sizeof entry,"%s/%s",p,e->d_name)>=(int)sizeof entry)continue;
            const ssize_t len=readlink(entry,target,sizeof target-1);
            if(len<=0 || len==(ssize_t)sizeof target-1)continue;
            target[len]=0;
            const char *needle=strstr(target,"functions/");
            if(!needle || (needle!=target && needle[-1]!='/') || strchr(needle+10,'/'))continue;
            usb_fn_add(f,needle+10);
        }
        closedir(links);
    }
    closedir(d);
}
static int usb_configfs(const char *sys,const struct usb_udc *u,struct usb_functions *f) {
    char base[PATH_MAX];
    snprintf(base,sizeof base,"%s/kernel/config/usb_gadget",sys);
    DIR *d=opendir(base);
    if(!d)return 0;
    struct usb_functions unbound={0};
    int found=0;
    for(struct dirent *e;(e=readdir(d));) {
        if(e->d_name[0]=='.')continue;
        char bound[256]="",p[PATH_MAX],binding[PATH_MAX];
        if(snprintf(p,sizeof p,"%s/%s/configs",base,e->d_name)>=(int)sizeof p ||
           snprintf(binding,sizeof binding,"%s/%s/UDC",base,e->d_name)>=(int)sizeof binding ||
           !check_line(binding,bound,sizeof bound))continue;
        if(bound[0] && u->id[0] && !strcmp(bound,u->id)){found=1;usb_fn_links(p,f);}
        else if(!bound[0])usb_fn_links(p,&unbound);
    }
    closedir(d);
    if(!found && !u->driver[0] && unbound.count){*f=unbound;return -1;}
    return found;
}
static void usb_print_fn(char out[48],const struct usb_functions *f,int bound) {
    const char *label=bound>0?"GADGET CFG":"UNBOUND CFG";
    int n=snprintf(out,48,"%s:",label);
    for(unsigned i=0;i<f->count;i++) {
        const size_t need=strlen(f->names[i])+1;
        if((size_t)n+need+(i+1<f->count?5u:0u)>=48) {
            snprintf(out+n,48-(size_t)n," +%u",f->count-i);
            return;
        }
        n+=snprintf(out+n,48-(size_t)n," %s",f->names[i]);
    }
    if(!f->count)snprintf(out+n,48-(size_t)n," no functions visible");
}
static void check_usb_at(const char *sys,char rows[6][48]) {
    usb_hosts(sys,rows);
    usb_role(sys,rows[2]);
    struct usb_udc u={0};usb_udc_scan(sys,&u);
    if(u.count>1)snprintf(rows[3],48,"DEVICE UDC: %.23s (+%u)",u.state[0]?u.state:"state unavailable",u.count-1);
    else snprintf(rows[3],48,"DEVICE UDC: %s",u.count?(u.state[0]?u.state:"state unavailable"):"not exposed");
    if(u.speed[0] && strcmp(u.speed,"UNKNOWN") && strcmp(u.speed,"unknown"))
        snprintf(rows[4],48,"DEVICE SPEED: %s",u.speed);
    else if(u.driver[0])snprintf(rows[4],48,"GADGET DRIVER: %.31s",u.driver);
    else snprintf(rows[4],48,"DEVICE SPEED: not reported");
    struct usb_functions f={0};
    const int bound=usb_configfs(sys,&u,&f);
    if(bound)usb_print_fn(rows[5],&f,bound);
    else if(u.driver[0] && u.speed[0] && strcmp(u.speed,"UNKNOWN") && strcmp(u.speed,"unknown"))
        snprintf(rows[5],48,"GADGET DRIVER: %.31s",u.driver);
    else snprintf(rows[5],48,"GADGET CFG: not exposed");
}
static void check_usb(char rows[6][48]) {check_usb_at("/sys",rows);}
#endif
