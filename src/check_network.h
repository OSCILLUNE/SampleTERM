/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_CHECK_NETWORK_H
#define SAMPLETERM_CHECK_NETWORK_H

#include <stdarg.h>
#include <sys/wait.h>

enum {NET_COLS=48, NET_LINES=64};
struct check_net {
    pid_t pid;
    int fd;
    uint64_t deadline;
    unsigned count, partial, last_probe_plus_one;
    char lines[32][NET_COLS];
    char status[NET_COLS];
};
struct net_text { unsigned count; char lines[NET_LINES][NET_COLS]; };
static void net_add(struct net_text *t,const char *fmt,...) __attribute__((format(printf,2,3)));
static void net_add(struct net_text *t,const char *fmt,...) {
    if(t->count>=NET_LINES)return;
    va_list ap;va_start(ap,fmt);
    vsnprintf(t->lines[t->count++],NET_COLS,fmt,ap);
    va_end(ap);
}
static uint64_t net_ms(void) {
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)<0)return 0;
    return (uint64_t)t.tv_sec*1000+(uint64_t)t.tv_nsec/1000000;
}
static void net_ipv4(char dst[INET_ADDRSTRLEN],unsigned value) {
    snprintf(dst,INET_ADDRSTRLEN,"%u.%u.%u.%u",value&255,(value>>8)&255,(value>>16)&255,value>>24);
}
static int net_default4(char gateway[INET_ADDRSTRLEN],char dev[IF_NAMESIZE]) {
    FILE *f=fopen("/proc/net/route","r");char b[256],iface[IF_NAMESIZE];
    unsigned best=UINT_MAX;int found=0;
    if(!f)return 0;
    while(fgets(b,sizeof b,f)) {
        unsigned dst,gw,flags,metric;
        if(sscanf(b,"%15s %x %x %x %*u %*u %u",iface,&dst,&gw,&flags,&metric)!=5 ||
           dst || !gw || (flags&3)!=3 || (found && metric>=best))continue;
        best=metric;found=1;
        net_ipv4(gateway,gw);snprintf(dev,IF_NAMESIZE,"%s",iface);
    }
    fclose(f);
    return found;
}
static const char *net_ipv4_method(const char *name,const char *address) {
    unsigned idx=if_nametoindex(name);
    if(idx) {
        char file[80],line[256];
        snprintf(file,sizeof file,"/run/systemd/netif/leases/%u",idx);
        FILE *f=fopen(file,"r");
        if(f) {
            int match=0;
            while(fgets(line,sizeof line,f)) {
                line[strcspn(line,"\r\n")]=0;
                if(!strncmp(line,"ADDRESS=",8) && !strcmp(line+8,address)){match=1;break;}
            }
            fclose(f);
            if(match)return "DHCP lease";
        }
    }
    // A configured method alone does not establish how the active address was assigned.
    FILE *f=fopen("/etc/network/interfaces","r");
    if(f) {
        char line[256],iface[IF_NAMESIZE],mode[32];
        while(fgets(line,sizeof line,f))if(sscanf(line," iface %15s inet %31s",iface,mode)==2 && !strcmp(iface,name)) {
            if(!strcmp(mode,"static")){fclose(f);return "static cfg";}
            if(!strcmp(mode,"dhcp")){fclose(f);return "DHCP cfg";}
        }
        fclose(f);
    }
    return "method unknown";
}
static void net_interfaces(struct net_text *t) {
    struct ifaddrs *list;
    if(getifaddrs(&list)!=0){net_add(t,"Cannot read network interfaces.");return;}
    for(const struct ifaddrs *i=list;i && t->count<NET_LINES;i=i->ifa_next) {
        if(!i->ifa_name)continue;
        int seen=0;
        for(const struct ifaddrs *j=list;j!=i;j=j->ifa_next)if(j->ifa_name && !strcmp(i->ifa_name,j->ifa_name)){seen=1;break;}
        if(seen)continue;
        net_add(t,"%.15s  %s / link %s",i->ifa_name,(i->ifa_flags&IFF_UP)?"UP":"DOWN",
            i->ifa_flags&IFF_LOOPBACK?"local":(i->ifa_flags&IFF_RUNNING)?"up":"down");
        int ipv4=0;
        for(const struct ifaddrs *j=i;j;j=j->ifa_next) {
            if(!j->ifa_name || strcmp(i->ifa_name,j->ifa_name) || !j->ifa_addr || j->ifa_addr->sa_family!=AF_INET)continue;
            char a[INET_ADDRSTRLEN],m[INET_ADDRSTRLEN]="?";
            if(!inet_ntop(AF_INET,&((struct sockaddr_in*)j->ifa_addr)->sin_addr,a,sizeof a))continue;
            if(j->ifa_netmask)inet_ntop(AF_INET,&((struct sockaddr_in*)j->ifa_netmask)->sin_addr,m,sizeof m);
            net_add(t,"  %s  %s",a,i->ifa_flags&IFF_LOOPBACK?"loopback":net_ipv4_method(i->ifa_name,a));
            net_add(t,"  mask %s",m);ipv4=1;
        }
        if(!ipv4)net_add(t,"  no IPv4 assigned");
    }
    freeifaddrs(list);
    if(!t->count)net_add(t,"No interfaces exposed.");
}
static void net_routes(struct net_text *t) {
    FILE *f=fopen("/proc/net/route","r");
    char b[256],iface[IF_NAMESIZE];
    while(f && fgets(b,sizeof b,f) && t->count+8<NET_LINES) {
        unsigned dst,gw,flags,metric,mask;
        if(sscanf(b,"%15s %x %x %x %*u %*u %u %x",iface,&dst,&gw,&flags,&metric,&mask)!=6 || !(flags&1))continue;
        char target[INET_ADDRSTRLEN],gateway[INET_ADDRSTRLEN],subnet[INET_ADDRSTRLEN];
        net_ipv4(target,dst);net_ipv4(gateway,gw);net_ipv4(subnet,mask);
        if(!dst)net_add(t,"default via %s",gateway);
        else net_add(t,"%s mask %s",target,subnet);
        net_add(t,"  dev %.15s metric %u",iface,metric);
        if(dst && gw)net_add(t,"  via %s",gateway);
    }
    if(f)fclose(f);
    if(!t->count)net_add(t,"No active IPv4 routes visible.");
    f=fopen("/etc/resolv.conf","r");
    unsigned entries=0;
    while(f && fgets(b,sizeof b,f) && entries<4) {
        char a[64];
        if(sscanf(b," nameserver %63s",a)!=1)continue;
        net_add(t,"DNS %.43s",a);entries++;
    }
    if(f)fclose(f);
    if(!entries)net_add(t,"No resolver address in resolv.conf.");
}
static const char *net_port_hint(unsigned port) {
    switch(port) {
    case 22:return "SSH";case 53:return "DNS";case 80:return "HTTP";
    case 111:return "rpcbind";case 139:return "NetBIOS";case 443:return "HTTPS";
    case 445:return "SMB";case 631:return "IPP";case 5353:return "mDNS";
    case 5900:return "VNC";case 8080:return "HTTP-alt";default:return "";
    }
}
static int net_decode_addr(const char *hex,int v6,char out[INET6_ADDRSTRLEN],const char **scope) {
    if(strlen(hex)!=(v6?32u:8u))return 0;
    unsigned words[4]={0};
    for(size_t i=0;i<strlen(hex);i++)if(!strchr("0123456789abcdefABCDEF",hex[i]))return 0;
    for(unsigned i=0;i<(v6?4u:1u);i++) {
        char word[9];memcpy(word,hex+i*8,8);word[8]=0;
        words[i]=(unsigned)strtoul(word,NULL,16);
    }
    if(!inet_ntop(v6?AF_INET6:AF_INET,words,out,INET6_ADDRSTRLEN))return 0;
    if(v6) {
        struct in6_addr a;
        memcpy(&a,words,sizeof a);
        *scope=IN6_IS_ADDR_UNSPECIFIED(&a)?"ALL BINDS":IN6_IS_ADDR_LOOPBACK(&a)?"LOOPBACK":"BOUND IP";
    } else {
        *scope=!words[0]?"ALL BINDS":((unsigned char*)words)[0]==127?"LOOPBACK":"BOUND IP";
    }
    return 1;
}
static const char *net_bound_interface(const struct ifaddrs *list,const char *address,int family) {
    for(const struct ifaddrs *i=list;i;i=i->ifa_next) {
        if(!i->ifa_name || !i->ifa_addr || i->ifa_addr->sa_family!=family)continue;
        const void *raw=family==AF_INET?(const void*)&((struct sockaddr_in*)i->ifa_addr)->sin_addr:
            (const void*)&((struct sockaddr_in6*)i->ifa_addr)->sin6_addr;
        char local[INET6_ADDRSTRLEN];
        if(inet_ntop(family,raw,local,sizeof local) && !strcmp(address,local))return i->ifa_name;
    }
    return NULL;
}
static void net_listeners(struct net_text *t) {
    static const char *const paths[]={"/proc/net/tcp","/proc/net/udp","/proc/net/tcp6","/proc/net/udp6"};
    static const char *const proto[]={"TCP4","UDP4","TCP6","UDP6"};
    unsigned files=0;
    struct ifaddrs *interfaces=NULL;
    (void)getifaddrs(&interfaces);
    for(unsigned i=0;i<4;i++) {
        FILE *f=fopen(paths[i],"r");
        if(!f)continue;
        files++;
        char b[512],hex[33];
        while(fgets(b,sizeof b,f) && t->count+3<NET_LINES) {
            unsigned port,state,remote_port;
            if(sscanf(b," %*u: %32[0-9A-Fa-f]:%x %*32[0-9A-Fa-f]:%x %x",hex,&port,&remote_port,&state)!=4 ||
               !port || port>65535 || (i%2?(state!=7 || remote_port!=0):state!=10))continue;
            char address[INET6_ADDRSTRLEN];const char *scope;
            if(!net_decode_addr(hex,i>=2,address,&scope))continue;
            const char *dev=!strcmp(scope,"BOUND IP")?
                net_bound_interface(interfaces,address,i>=2?AF_INET6:AF_INET):NULL;
            if(dev)net_add(t,"%s %-5u IF %.15s %s",proto[i],port,dev,net_port_hint(port));
            else net_add(t,"%s %-5u %s %s",proto[i],port,scope,net_port_hint(port));
            net_add(t," %.45s",address);
        }
        fclose(f);
    }
    if(interfaces)freeifaddrs(interfaces);
    if(!t->count)net_add(t,files?"No sockets shown.":"Socket tables unavailable.");
    net_add(t,"Names are port hints, not process IDs.");
    net_add(t,"Bind scope is not firewall reachability.");
}
static unsigned net_daemons(struct net_text *t) {
    static const char *const names[]={"NetworkManager","systemd-network","systemd-resolve","connmand",
        "dhcpcd","udhcpc","dnsmasq","sshd","dropbear","avahi-daemon"};
    unsigned char found[sizeof names/sizeof *names]={0};
    DIR *d=opendir("/proc");
    if(!d)return 0;
    for(struct dirent *e;(e=readdir(d));) {
        if(e->d_name[0]<'1' || e->d_name[0]>'9' || strspn(e->d_name,"0123456789")!=strlen(e->d_name))continue;
        char path[64],comm[32];
        if(snprintf(path,sizeof path,"/proc/%s/comm",e->d_name)>=(int)sizeof path || !check_line(path,comm,sizeof comm))continue;
        for(unsigned j=0;j<sizeof names/sizeof *names;j++)if(!strcmp(comm,names[j]))found[j]=1;
    }
    closedir(d);
    unsigned total=0;
    for(unsigned j=0;j<sizeof names/sizeof *names;j++)if(found[j]) {
        ++total;
        net_add(t,"Running: %s",j==1?"systemd-networkd":j==2?"systemd-resolved":names[j]);
    }
    if(!found[0])net_add(t,"NetworkManager: process not detected");
    return total;
}
static void net_hosts(struct net_text *t) {
    FILE *f=fopen("/etc/hosts","r");
    char b[512];
    while(f && fgets(b,sizeof b,f) && t->count<NET_LINES) {
        b[strcspn(b,"#\r\n")]=0;
        char *p=b+strspn(b," \t");
        if(*p)net_add(t,"%s",p);
    }
    if(f)fclose(f);
    if(!t->count)net_add(t,"No /etc/hosts entries visible.");
}
#include "check_dhcp.h"
static const char *const net_probe_labels[NET_PROBE_COUNT]={"Ping default gateway","Trace default gateway",
    "Ping public DNS (8.8.8.8)","Trace public DNS (8.8.8.8)",
    "DHCP offer (no change)"};
static void check_net_stop(struct check_net *n) {
    if(!n->pid)return;
    kill(n->pid,SIGKILL);
    while(waitpid(n->pid,NULL,0)<0 && errno==EINTR){}
    close(n->fd);n->pid=0;
    snprintf(n->status,NET_COLS,"Probe canceled.");
}
static void net_capture(struct check_net *n,int c) {
    if(c=='\r')return;
    if(!n->partial && c!='\n') {
        if(n->count==sizeof n->lines/sizeof *n->lines){
            memmove(n->lines,n->lines+1,sizeof n->lines-sizeof n->lines[0]);n->count--;
        }
        n->lines[n->count++][0]=0;
        n->partial=1;
    }
    if(c=='\n'){n->partial=0;return;}
    unsigned pos=n->partial-1;
    if(pos<NET_COLS-1) {
        n->lines[n->count-1][pos]=(c>=32 && c<127)?(char)c:' ';
        n->lines[n->count-1][pos+1]=0;
        n->partial++;
    }
}
static int check_net_poll(struct check_net *n) {
    if(!n->pid)return 0;
    char b[512];ssize_t got;int changed=0;
    for(unsigned i=0;i<6 && (got=read(n->fd,b,sizeof b))>0;i++) {
        changed=1;
        for(ssize_t p=0;p<got;p++)net_capture(n,(unsigned char)b[p]);
    }
    int result;pid_t done=waitpid(n->pid,&result,WNOHANG);
    if(done==n->pid || (done<0 && errno==ECHILD)) {
        while((got=read(n->fd,b,sizeof b))>0)for(ssize_t p=0;p<got;p++)net_capture(n,(unsigned char)b[p]);
        close(n->fd);n->pid=0;
        if(n->last_probe_plus_one==NET_DHCP_REQUEST+1) {
            snprintf(n->status,NET_COLS,"%s",done>0 && WIFEXITED(result)?
                (WEXITSTATUS(result)==0?"Offer seen (not installed).":WEXITSTATUS(result)==1?
                 "No DHCP offer seen.":"DHCP test could not finish."):
                "DHCP test interrupted.");
            return 1;
        }
        snprintf(n->status,NET_COLS,"%s",done>0 && WIFEXITED(result)?
            (WEXITSTATUS(result)==0?"Done; inspect replies below.":WEXITSTATUS(result)==127?
             "Tool not installed on this firmware.":"No reply or probe failed; see output."):
            "Probe interrupted.");
        return 1;
    }
    if(net_ms()>=n->deadline) {
        check_net_stop(n);
        snprintf(n->status,NET_COLS,"Stopped at the 10-second limit.");
        return 1;
    }
    return changed;
}
static void check_net_start(struct check_net *n,unsigned probe) {
    if(n->pid || probe>=NET_PROBE_COUNT)return;
    n->count=n->partial=0;n->last_probe_plus_one=probe+1;
    char target[INET_ADDRSTRLEN]="8.8.8.8",iface[IF_NAMESIZE];
    if(probe<=NET_TRACE_GATEWAY && !net_default4(target,iface)) {
        snprintf(n->status,NET_COLS,"No default IPv4 gateway. No packets sent.");
        return;
    }
    struct net_dhcp_link dhcp={0};
    if(probe==NET_DHCP_REQUEST) {
        const int candidates=net_dhcp_select(&dhcp);
        if(candidates!=1) {
            snprintf(n->status,NET_COLS,"%s",candidates<0?"Cannot inspect interfaces.":
                candidates>1?"Several address-free links; no test sent.":
                "No eligible link without IPv4 or lease.");
            return;
        }
    }
    int trace=(probe==NET_TRACE_GATEWAY || probe==NET_TRACE_PUBLIC),fds[2];
    if(pipe2(fds,O_CLOEXEC)<0) {
        snprintf(n->status,NET_COLS,"Cannot open probe output.");return;
    }
    int flags=fcntl(fds[0],F_GETFL);
    if(flags<0 || fcntl(fds[0],F_SETFL,flags|O_NONBLOCK)<0){
        close(fds[0]);close(fds[1]);snprintf(n->status,NET_COLS,"Cannot read probe output.");return;
    }
    pid_t child=fork();
    if(child==0) {
        close(fds[0]);
        if(dup2(fds[1],STDOUT_FILENO)<0 || dup2(fds[1],STDERR_FILENO)<0)_exit(126);
        close(fds[1]);
        if(probe==NET_DHCP_REQUEST)_exit(net_dhcp_run(&dhcp));
        const char *tool=trace?"traceroute":"ping";
        const char *const dirs[]={"/usr/bin","/bin","/usr/sbin","/sbin"};
        char path[64];
        for(unsigned i=0;i<sizeof dirs/sizeof *dirs;i++) {
            snprintf(path,sizeof path,"%s/%s",dirs[i],tool);
            if(trace)execl(path,tool,"-n","-m","8","-q","1","-w","1",target,(char*)NULL);
            else execl(path,tool,"-n","-c","3","-W","1",target,(char*)NULL);
        }
        _exit(127);
    }
    close(fds[1]);
    if(child<0){close(fds[0]);snprintf(n->status,NET_COLS,"Cannot start probe.");return;}
    n->fd=fds[0];n->pid=child;n->deadline=net_ms()+10000;
    if(probe==NET_DHCP_REQUEST)snprintf(n->status,NET_COLS,"Waiting for DHCP offer on %s ...",dhcp.name);
    else snprintf(n->status,NET_COLS,"Running %s to %s ...",trace?"trace":"ping",target);
}
static const char *check_net_collect(const struct check_net *n,unsigned page,unsigned probe,struct net_text *t) {
    static const char *const titles[NET_PAGES]={"INTERFACES / IPv4","IPv4 ROUTES / DNS","TCP LISTEN / UDP BIND",
        "NETWORK PROCESSES","LOCAL HOSTS","ACTIVE TESTS"};
    *t=(struct net_text){0};
    if(page>=NET_PAGES)page=0;
    switch(page) {
    case NET_INTERFACES:net_interfaces(t);break;
    case NET_ROUTES:net_routes(t);break;
    case NET_LISTENERS:net_listeners(t);break;
    case NET_SERVICES:(void)net_daemons(t);net_add(t,"Passwords: stock Developer Mode only");break;
    case NET_HOSTS:net_hosts(t);break;
    case NET_PROBES:
        net_add(t,"Target: %s",net_probe_labels[probe%NET_PROBE_COUNT]);
        if(n->last_probe_plus_one && n->last_probe_plus_one!=probe+1)
            net_add(t,"Last: %s",net_probe_labels[n->last_probe_plus_one-1]);
        net_add(t,"%s",n->status[0]?n->status:"No test started. PLAY sends probes.");
        for(unsigned i=0;i<n->count;i++)net_add(t,"%s",n->lines[i]);
        break;
    }
    return titles[page];
}
static unsigned check_net_show(const struct check_net *n,unsigned page,unsigned offset,unsigned probe,char rows[6][48]) {
    struct net_text t;
    const char *title=check_net_collect(n,page,probe,&t);
    const unsigned maxoff=t.count>5?t.count-5:0;
    if(offset>maxoff)offset=maxoff;
    memset(rows,0,6*NET_COLS);
    snprintf(rows[0],NET_COLS,"%u/%u %s %s",page+1,NET_PAGES,title,maxoff?"[DATA: scroll]":"");
    for(unsigned i=0;i<5 && i+offset<t.count;i++)memcpy(rows[i+1],t.lines[i+offset],NET_COLS);
    return maxoff;
}

#endif
