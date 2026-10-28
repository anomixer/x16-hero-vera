#include <stdint.h>
#include "apple2e.h"
#include "disk.h"
#include "fm.h"
#include "asset_table.h"
#include "fm_table.h"
#if VERA_BASE == 0xC400
#define YM_SEL (*(volatile uint8_t *)0xC0C0)
#define YM_DATA (*(volatile uint8_t *)0xC0C1)
#else
#define YM_SEL (*(volatile uint8_t *)0xC0A0)
#define YM_DATA (*(volatile uint8_t *)0xC0A1)
#endif
static uint8_t present, active, cached = 255, looping, delay;
static uint16_t starts[5], source, end, begin, loopBegin, remaining, distance, output;
static uint8_t literal;
static uint8_t history[2048];
static void writeFM(uint8_t reg, uint8_t value) {
    uint16_t timeout = 1024;
    while ((YM_DATA & 0x80) && --timeout) {}
    YM_SEL = reg; YM_DATA = value;
}
void fmStop(void) {
    active = 0;
    if (present) for (uint8_t i=0;i<8;i++) writeFM(8,i);
}
static void resetFM(void) {
    fmStop();
    for (uint16_t r=0x20;r<256;r++) writeFM((uint8_t)r,0);
    writeFM(0x1b,0); writeFM(0x18,0); writeFM(0x19,0); writeFM(0x19,0x80);
}
uint8_t fmPresent(void) { return present; }
void fmInit(void) {
    present=active=0; cached=255;
    uint16_t timeout=65535;
    while ((YM_DATA & 0x80) && --timeout) {}
    if (!timeout || (YM_DATA & 0x7c)) return;
    uint8_t status;
#if VERA_BASE == 0xC400
    __asm__ volatile("lda #$14\nsta $c0c0\nlda #$30\nsta $c0c1\nlda $c0c1" : "=a"(status) : : "memory");
#else
    __asm__ volatile("lda #$14\nsta $c0a0\nlda #$30\nsta $c0a1\nlda $c0a1" : "=a"(status) : : "memory");
#endif
    if (status != 0x80) return;
    timeout=65535;
    do {status=YM_DATA;if(status==0){present=1;resetFM();return;}} while(status==0x80 && --timeout);
}
static uint32_t assetOffset(const char *key) {
    for(uint8_t i=0;i<ASSET_COUNT;i++) {
        const char *a=assetTable[i].key,*b=key;
        while(*a && *a==*b){a++;b++;}
        if(!*a && !*b)return assetTable[i].offset;
    }
    return 0;
}
static void rewindStream(void) {
    source=begin; remaining=output=delay=0;
}
uint8_t fmPlay(uint8_t track) {
    if(!present || track>=5)return 0;
    fmStop();
    uint8_t group=track<2?track:2;
    if(cached!=group) {
        uint8_t first=group==2?2:group,last=group==2?4:group;
        uint16_t address=0;
        for(uint8_t i=first;i<=last;i++) {
            starts[i]=address;
            if(!disk_load_music(assetOffset("FM")+fmTracks[i].offset,address,fmTracks[i].length)) {
                present=0;cached=255;
                disk_load_music(assetOffset("MUSIC"),0,36743);
                return 0;
            }
            address+=fmTracks[i].length;
        }
        cached=group;
    }
    resetFM();
    begin=starts[track];end=begin+fmTracks[track].length;
    loopBegin=begin+fmTracks[track].loop_offset;
    looping=track<2;rewindStream();active=1;return 1;
}
static uint8_t packedByte(void) {
    if(source>=end){active=0;return 0;}
    source++;return VERA.data0;
}
static uint8_t streamByte(void) {
    if(!remaining) {
        uint8_t tag=packedByte(); literal=tag<128;
        remaining=literal?tag:(tag&127)+3;
        if(!literal){distance=packedByte();distance|=(uint16_t)packedByte()<<8;}
        if(!remaining){active=0;return 0xff;}
    }
    uint8_t value=literal?packedByte():history[(output-distance)&2047];
    history[output&2047]=value;output++;remaining--;return value;
}
void fmTick(void) {
    if(!active)return;
    if(delay){delay--;return;}
    VERA.control=0;vera_set_addr(VERA_INC_BANK1,source);
    VERA.control=1;VERA.address_hi=VERA_INC_BANK1;
    for(uint16_t budget=0;budget<2048 && active;budget++) {
        uint8_t b=streamByte();
        if(b<128){delay=b;break;}
        if(b<0xc0){uint8_t value=streamByte();VERA.address=0xf9c0+(b&63);VERA.data1=value;}
        else if(b<0xe0){uint8_t n=(b&31)+1;while(n--){uint8_t r=streamByte(),v=streamByte();writeFM(r,v);}}
        else if(b==255){
            if(!looping){fmStop();break;}
            begin=loopBegin;rewindStream();
            VERA.control=0;vera_set_addr(VERA_INC_BANK1,source);
            VERA.control=1;
        }
    }
    VERA.control=0;
}
