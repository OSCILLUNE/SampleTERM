/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SAMPLETERM_SAMPLECHECK_H
#define SAMPLETERM_SAMPLECHECK_H
enum { NET_INTERFACES, NET_ROUTES, NET_LISTENERS, NET_SERVICES, NET_HOSTS, NET_PROBES, NET_PAGES };
enum { NET_PING_GATEWAY, NET_TRACE_GATEWAY, NET_PING_PUBLIC, NET_TRACE_PUBLIC, NET_DHCP_REQUEST, NET_PROBE_COUNT };
enum { CHECK_SYSTEM, CHECK_PADS, CHECK_KEYS, CHECK_LCD, CHECK_AUDIO, CHECK_NET, CHECK_STORAGE, CHECK_USB, CHECK_COUNT };
static const struct { unsigned note; const char *label; } check_keys[]={
    {6,"SAMPLE"},{7,"SEQ"},{1,"PAD FX"},{0,"KNOB FX"},{49,"SHIFT"},{35,"PAD BANK"},
    {9,"ERASE"},{11,"NOTE REPEAT"},{12,"B1"},{13,"B2"},{14,"B3"},{75,"CHOP"},
    {43,"MUTE"},{74,"LOOP"},{40,"16 LEVELS"},{36,"SAMPLE SELECT"},{53,"TAP TEMPO"},
    {55,"MINUS"},{54,"PLUS"},{73,"SAMPLE REC"},{80,"SEQ REC"},{81,"STOP"},
    {82,"PLAY"},{111,"DATA PUSH"}
};
static const struct { unsigned cc; const char *label; } check_knobs[]={
    {100,"DATA TURN"},{16,"K1"},{17,"K2"},{18,"K3"},{19,"MAIN VOL"},{20,"FADER"}
};
enum { CHECK_KEY_COUNT=sizeof check_keys/sizeof check_keys[0], CHECK_KNOB_COUNT=sizeof check_knobs/sizeof check_knobs[0] };
struct check_panel {
    unsigned char keys[CHECK_KEY_COUNT], held[CHECK_KEY_COUNT], knobs[CHECK_KNOB_COUNT], values[CHECK_KNOB_COUNT];
    const char *last;
    unsigned value;
    int data_position;
};
static inline void check_key(struct check_panel *p,unsigned note,int pressed) {
    for(unsigned i=0;i<CHECK_KEY_COUNT;i++)if(check_keys[i].note==note) {
        p->held[i]=(unsigned char)pressed;
        if(pressed){p->keys[i]=1;p->last=check_keys[i].label;p->value=128;}
        break;
    }
}
static inline void check_cc(struct check_panel *p,unsigned cc,unsigned value) {
    for(unsigned i=0;i<CHECK_KNOB_COUNT;i++)if(check_knobs[i].cc==cc) {
        if(i==0){if(!value)break;p->data_position=(p->data_position+128+(value<=64?(int)value:(int)value-128))%128;}
        p->knobs[i]=1;p->values[i]=(unsigned char)value;p->last=check_knobs[i].label;p->value=value;break;
    }
}
#endif
