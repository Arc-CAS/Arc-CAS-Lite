#pragma once
#include <cstdint>

// STM32H750, RM0433. This port only touches the peripherals on Seed2 DFM Rev5.
namespace seed {
constexpr uintptr_t RCC=0x58024400u,PWR=0x58024800u,FLASH=0x52002000u;
constexpr uintptr_t FMC=0x52004000u,QSPI=0x52005000u,SPI1=0x40013000u;
constexpr uintptr_t Qbase=0x90000000u,Image=Qbase+0x40000u,ImageEnd=Qbase+0x800000u;
constexpr uintptr_t SDRAM=0xc0000000u, StackEnd=0x24080000u;
inline volatile uint32_t& reg(uintptr_t base,unsigned offset=0) {
    return *reinterpret_cast<volatile uint32_t*>(base+offset);
}
inline void replace(volatile uint32_t& target,uint32_t mask,uint32_t value) {
    target=(target&~mask)|(value&mask);
}
inline void barrier(){asm volatile("dsb\nisb" ::: "memory");}
inline bool wait(volatile uint32_t& target,uint32_t mask,uint32_t value,unsigned budget=16000000) {
    while((target&mask)!=value) if(--budget==0) return false;
    return true;
}
inline void delayCycles(uint32_t cycles) {
    for(volatile uint32_t i=0;i<cycles;++i) asm volatile("nop");
}
struct Pin {
    unsigned port,no;
    constexpr uintptr_t base()const {return 0x58020000u+1024*port;}
    void mode(unsigned m,unsigned pull=0,unsigned af=0)const {
        int shift=2*no;
        replace(reg(base(),0x0c),3u<<shift,pull<<shift);
        replace(reg(base(),0x08),3u<<shift,3u<<shift);
        if(m==2) replace(reg(base(),0x20+(no/8)*4),15u<<((no%8)*4),af<<((no%8)*4));
        replace(reg(base()),3u<<shift,m<<shift);
    }
    void out(bool high)const {reg(base(),0x18)=1u<<(no+(high?0:16));}
    bool read()const {return reg(base(),0x10)&(1u<<no);}
};

// Indirect transfers are also used by the host's external Flash loader.
// The firmware never issues program/erase commands during regular boot.
inline void enableStorage() {
    reg(RCC,0xe0)|=(1u<<5)|(1u<<6);
    reg(RCC,0xd4)|=1u<<14;
    reg(RCC,0x7c)|=1u<<14;
    reg(RCC,0x7c)&=~(1u<<14);
    barrier();
    Pin{6,6}.mode(2,1,10);Pin{5,10}.mode(2,0,9);
    Pin{5,8}.mode(2,0,10);Pin{5,9}.mode(2,0,10);
    Pin{5,7}.mode(2,1,9);Pin{5,6}.mode(2,1,9);
    reg(QSPI,4)=(22u<<16)|(4u<<8);
    reg(QSPI)=(3u<<24)|(1u<<4)|1u;
}
inline bool transfer(uint8_t op,uint32_t address=0,uint8_t* buf=nullptr,uint32_t size=0,bool input=false) {
    auto& sr=reg(QSPI,8);
    if(!wait(sr,32,0)) return false;
    reg(QSPI,0x0c)=0x1b;
    if(size) reg(QSPI,0x10)=size-1;
    uint32_t cmd=op | 1u<<8;
    if(address) cmd|=(1u<<10)|(2u<<12);
    if(size) cmd|=1u<<24;
    if(input) cmd|=1u<<26;
    reg(QSPI,0x14)=cmd;
    if(address) reg(QSPI,0x18)=address-Qbase;
    auto* fifo=reinterpret_cast<volatile uint8_t*>(QSPI+0x20);
    for(unsigned i=0;i<size;++i) {
        if(!wait(sr,4,4,200000)) return false;
        if(input) buf[i]=*fifo;
        else *fifo=buf[i];
    }
    return wait(sr,2,2) && !(sr&1);
}
inline bool storageID() {
    uint8_t id[3]={};
    return transfer(0x9f,0,id,3,true) && id[0]==0x9d && id[1]==0x60 && id[2]==0x17;
}
} // namespace seed
