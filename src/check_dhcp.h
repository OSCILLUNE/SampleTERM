/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_CHECK_DHCP_H
#define SAMPLETERM_CHECK_DHCP_H

#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <net/if_arp.h>
#include <sys/random.h>

enum { DHCP_PACKET=328, DHCP_FIXED=240 };
struct net_dhcp_link { unsigned ifindex; unsigned char mac[6]; char name[IF_NAMESIZE]; };
static int net_dhcp_select(struct net_dhcp_link *out) {
    struct ifaddrs *list;
    if(getifaddrs(&list)<0)return -1;
    unsigned count=0;
    for(const struct ifaddrs *i=list;i;i=i->ifa_next) {
        if(!i->ifa_addr || i->ifa_addr->sa_family!=AF_PACKET || !i->ifa_name ||
           (i->ifa_flags&(IFF_LOOPBACK|IFF_UP|IFF_RUNNING|IFF_BROADCAST))!=(IFF_UP|IFF_RUNNING|IFF_BROADCAST))continue;
        const struct sockaddr_ll *link=(const struct sockaddr_ll *)i->ifa_addr;
        if(link->sll_ifindex<1 || link->sll_hatype!=ARPHRD_ETHER || link->sll_halen!=6 ||
           (count && out->ifindex==(unsigned)link->sll_ifindex))continue;
        int has_ipv4=0;
        for(const struct ifaddrs *j=list;j;j=j->ifa_next)
            if(j->ifa_name && j->ifa_addr && !strcmp(j->ifa_name,i->ifa_name) && j->ifa_addr->sa_family==AF_INET) {
                has_ipv4=1;break;
            }
        if(has_ipv4)continue;
        char lease[80];
        snprintf(lease,sizeof lease,"/run/systemd/netif/leases/%d",link->sll_ifindex);
        if(access(lease,F_OK)==0)continue;
        if(++count==1) {
            out->ifindex=(unsigned)link->sll_ifindex;
            memcpy(out->mac,link->sll_addr,sizeof out->mac);
            snprintf(out->name,sizeof out->name,"%s",i->ifa_name);
        } else break;
    }
    freeifaddrs(list);
    return (int)count;
}
static void net_dhcp_put16(unsigned char *p,unsigned v) {
    p[0]=(unsigned char)(v>>8);p[1]=(unsigned char)v;
}
static unsigned net_dhcp_get16(const unsigned char *p) {
    return (unsigned)p[0]*256+p[1];
}
static void net_dhcp_discover(unsigned char packet[DHCP_PACKET],const unsigned char xid[4],const unsigned char mac[6]) {
    memset(packet,0,DHCP_PACKET);
    packet[0]=0x45;packet[8]=64;packet[9]=17;
    net_dhcp_put16(packet+2,DHCP_PACKET);
    memset(packet+16,255,4);
    unsigned sum=0;
    for(unsigned i=0;i<20;i+=2)sum+=net_dhcp_get16(packet+i);
    sum=(sum&65535)+(sum>>16);
    net_dhcp_put16(packet+10,~sum);
    net_dhcp_put16(packet+20,68);net_dhcp_put16(packet+22,67);
    net_dhcp_put16(packet+24,DHCP_PACKET-20);
    unsigned char *b=packet+28;
    b[0]=1;b[1]=1;b[2]=6;b[10]=0x80;
    memcpy(b+4,xid,4);memcpy(b+28,mac,6);
    static const unsigned char tail[]={99,130,83,99,53,1,1,255};
    memcpy(b+236,tail,sizeof tail);
}
static int net_dhcp_offer(const unsigned char *p,size_t n,const unsigned char xid[4],const unsigned char mac[6],
                           unsigned char offered[4],unsigned char server[4]) {
    if(n<28 || (p[0]>>4)!=4 || p[9]!=17 || (net_dhcp_get16(p+6)&0x3fffu))return 0;
    const unsigned ihl=(unsigned)(p[0]&15u)*4,total=net_dhcp_get16(p+2);
    if(ihl<20 || total>n || total<ihl+8+DHCP_FIXED)return 0;
    const unsigned char *udp=p+ihl;
    const unsigned udp_len=net_dhcp_get16(udp+4);
    if(net_dhcp_get16(udp)!=67 || net_dhcp_get16(udp+2)!=68 || udp_len>total-ihl || udp_len<8+DHCP_FIXED)return 0;
    const unsigned char *b=udp+8;
    static const unsigned char cookie[]={99,130,83,99};
    if(b[0]!=2 || b[1]!=1 || b[2]!=6 || memcmp(b+4,xid,4) || memcmp(b+28,mac,6) ||
       memcmp(b+236,cookie,4) || b[16]==0 || b[16]>=224)return 0;
    unsigned type=0;
    memcpy(server,p+12,4);
    for(unsigned i=DHCP_FIXED;i<udp_len-8;) {
        const unsigned tag=b[i++];
        if(tag==255)break;
        if(!tag)continue;
        if(i>=udp_len-8)return 0;
        const unsigned len=b[i++];
        if(len>udp_len-8-i)return 0;
        if(tag==53 && len==1)type=b[i];
        if(tag==54 && len==4)memcpy(server,b+i,4);
        i+=len;
    }
    if(type!=2)return 0;
    memcpy(offered,b+16,4);
    return 1;
}
static int net_dhcp_run(const struct net_dhcp_link *expected) {
    struct net_dhcp_link current={0};
    if(net_dhcp_select(&current)!=1 || current.ifindex!=expected->ifindex ||
       memcmp(current.mac,expected->mac,6)) {
        dprintf(STDOUT_FILENO,"Link changed or got an address. Not sent.\n");return 2;
    }
    unsigned char xid[4];
    if(getrandom(xid,sizeof xid,GRND_NONBLOCK)!=sizeof xid) {
        dprintf(STDOUT_FILENO,"Could not create DHCP transaction ID.\n");return 2;
    }
    const int fd=socket(AF_PACKET,SOCK_DGRAM|SOCK_NONBLOCK|SOCK_CLOEXEC,htons(ETH_P_IP));
    struct sockaddr_ll dest={.sll_family=AF_PACKET,.sll_protocol=htons(ETH_P_IP),
        .sll_ifindex=(int)expected->ifindex};
    if(fd<0 || bind(fd,(struct sockaddr *)&dest,sizeof dest)<0) {
        dprintf(STDOUT_FILENO,"Link access unavailable: %.19s\n",strerror(errno));
        if(fd>=0)close(fd);
        return 2;
    }
    dest.sll_halen=6;
    memset(dest.sll_addr,255,6);
    unsigned char packet[DHCP_PACKET];
    net_dhcp_discover(packet,xid,expected->mac);
    for(unsigned attempt=0;attempt<3;attempt++) {
        struct net_dhcp_link now={0};
        if(net_dhcp_select(&now)!=1 || now.ifindex!=expected->ifindex || memcmp(now.mac,expected->mac,6)) {
            dprintf(STDOUT_FILENO,"Link changed or got an address. Stopped.\n");close(fd);return 2;
        }
        if(sendto(fd,packet,sizeof packet,0,(struct sockaddr *)&dest,sizeof dest)!=(ssize_t)sizeof packet) {
            dprintf(STDOUT_FILENO,"Could not send: %.24s\n",strerror(errno));close(fd);return 2;
        }
        const uint64_t start=net_ms();
        struct pollfd f={.fd=fd,.events=POLLIN};
        for(unsigned loops=0;loops<512;loops++) {
            const uint64_t elapsed=net_ms()-start;
            if(elapsed>=2000)break;
            if(poll(&f,1,(int)(2000-elapsed))<=0)break;
            if(!(f.revents&POLLIN))break;
            unsigned char msg[1536],ip[4],server[4];
            const ssize_t len=recv(fd,msg,sizeof msg,0);
            if(len<=0 || !net_dhcp_offer(msg,(size_t)len,xid,expected->mac,ip,server))continue;
            char a[INET_ADDRSTRLEN],s[INET_ADDRSTRLEN];
            if(inet_ntop(AF_INET,ip,a,sizeof a) && inet_ntop(AF_INET,server,s,sizeof s))
                dprintf(STDOUT_FILENO,"Interface: %s\nOffered IPv4: %s\nDHCP server: %s\nNo address or route changed.\n",expected->name,a,s);
            close(fd);return 0;
        }
    }
    close(fd);
    dprintf(STDOUT_FILENO,"No matching offer after 3 tries.\nThis does not prove DHCP is absent.\n");return 1;
}

#endif
