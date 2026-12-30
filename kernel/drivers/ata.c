#include <stdint.h>
#include "ata.h"
static void out(uint16_t p,uint8_t v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static uint8_t in(uint16_t p){uint8_t v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static uint16_t word(void){uint16_t v; __asm__ volatile("inw %1,%0":"=a"(v):"Nd"((uint16_t)0x1f0));return v;}
static void delay(void){for(unsigned i=0;i<4;i++) (void)in(0x3f6);}
static int wait_drq(void){
    for(unsigned i=0;i<1000000;i++){
        uint8_t s=in(0x1f7);
        if(!s || s==255) return -1;
        if(s&128) continue;
        if(s&0x21) return -1;
        if(s&8) return 0;
    }
    return -1;
}
int ata_identify(uint16_t *data){
    out(0x3f6,2);
    out(0x1f6,0xa0);delay();
    out(0x1f2,0);out(0x1f3,0);out(0x1f4,0);out(0x1f5,0);
    out(0x1f7,0xec);delay();
    if(wait_drq()) return -1;
    for(unsigned i=0;i<256;i++) data[i]=word();
    delay();return 0;
}
int ata_read_sector(uint32_t lba,uint16_t *data){
    if(lba>=0x10000000u) return -1;
    out(0x1f6,(uint8_t)(0xe0|(lba>>24)));delay();
    out(0x1f2,1);out(0x1f3,(uint8_t)lba);
    out(0x1f4,(uint8_t)(lba>>8));out(0x1f5,(uint8_t)(lba>>16));
    out(0x1f7,0x20);delay();
    if(wait_drq()) return -1;
    for(unsigned i=0;i<256;i++) data[i]=word();
    delay();return 0;
}

int ata_write_sector(uint32_t lba,const uint16_t *data){
    if(lba==0 || lba>=0x10000000u) return -1;
    out(0x1f6,(uint8_t)(0xe0|(lba>>24)));delay();
    out(0x1f2,1);out(0x1f3,(uint8_t)lba);
    out(0x1f4,(uint8_t)(lba>>8));out(0x1f5,(uint8_t)(lba>>16));
    out(0x1f7,0x30);delay();
    if(wait_drq()) return -1;
    for(unsigned i=0;i<256;i++)
        __asm__ volatile("outw %0,%1"::"a"(data[i]),"Nd"((uint16_t)0x1f0));
    delay();
    for(unsigned i=0;i<1000000;i++){
        uint8_t s=in(0x1f7);
        if(s&128) continue;
        if(!s || s==255 || (s&0x21)) return -1;
        if(s&8) continue;
        out(0x1f7,0xe7);delay();
        for(unsigned j=0;j<1000000;j++){
            s=in(0x1f7);
            if(s&128) continue;
            return (!s || s==255 || (s&0x29)) ? -1 : 0;
        }
        return -1;
    }
    return -1;
}
