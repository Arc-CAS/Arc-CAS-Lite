#include "h750.hpp"

namespace {
using namespace seed;
[[noreturn]] void fault() { for(;;) asm volatile("wfi"); }
void clockTree() {
    // LDO, VOS1. 16 MHz HSE / 4 × 200 / 2 -> CPU 400 MHz, HCLK 200 MHz.
    replace(reg(PWR,0x0c),7,2);
    if(!wait(reg(PWR,4),1<<13,1<<13)) fault();
    replace(reg(PWR,0x18),3<<14,3<<14);
    if(!wait(reg(PWR,0x18),1<<13,1<<13)) fault();
    reg(RCC)|=1<<16;
    if(!wait(reg(RCC),1<<17,1<<17)) fault();
    replace(reg(FLASH),0x3f,0x24);
    if(!wait(reg(FLASH),15,4)) fault();
    reg(RCC,0x18)=0x48;reg(RCC,0x1c)=0x440;reg(RCC,0x20)=0x40;
    reg(RCC,0x28)=2|(4u<<4);
    reg(RCC,0x2c)=(2u<<2)|(1u<<16)|(1u<<17);
    reg(RCC,0x30)=199|(1u<<9)|(9u<<16)|(1u<<24);
    reg(RCC)|=1u<<24;
    if(!wait(reg(RCC),1u<<25,1u<<25)) fault();
    replace(reg(RCC,0x10),7,3);
    if(!wait(reg(RCC,0x10),0x38,0x18)) fault();
    barrier();
}
void dram() {
    reg(RCC,0xe0)|=0x1ff;
    reg(RCC,0xd4)|=1u<<12;
    barrier();
    constexpr uint16_t masks[]={0,0,0,0xc703,0xff83,0xf83f,0x8137,0xff2c,0x06ff};
    for(unsigned port=3;port<9;++port) for(unsigned pin=0;pin<16;++pin)
        if(masks[port]&(1u<<pin)) Pin{port,pin}.mode(2,0,12);
    // Bank 1, 9 column, 13 row, 32-bit, 4-bank SDRAM, CL3, 100 MHz.
    reg(FMC,0x140)=1u|(2u<<2)|(2u<<4)|(1u<<6)|(3u<<7)|(2u<<10)|(1u<<12);
    reg(FMC,0x148)=1u|(6u<<4)|(3u<<8)|(7u<<12)|(2u<<16)|(15u<<20)|(9u<<24);
    reg(FMC)|=1u<<31;
    auto command=[](uint32_t c) {reg(FMC,0x150)=c|16u;barrier();delayCycles(600);};
    command(1);delayCycles(100000);
    command(2);command(3|(7u<<5));command(4|(0x232u<<9));
    reg(FMC,0x154)=740u<<1;
    barrier();
    // Uncached write/read test before enabling Normal memory access.
    auto* ram=reinterpret_cast<volatile uint32_t*>(SDRAM);
    for(unsigned i=0;i<24;++i) ram[1u<<i]=0xa5c30000u+i;
    for(unsigned i=0;i<24;++i) if(ram[1u<<i]!=0xa5c30000u+i) fault();
}
void regions() {
    // MPU region 0 makes SDRAM normal WBWA, region 1 marks the heap XN.
    reg(0xe000ed94)=0;barrier();
    for(int i=0;i<2;++i) {
        reg(0xe000ed98)=i;
        reg(0xe000ed9c)=SDRAM+(i?0x800000u:0u);
        reg(0xe000eda0)=(i?(1u<<28):0)|(3u<<24)|(1u<<19)|(3u<<16)|((i?22u:25u)<<1)|1u;
    }
    reg(0xe000ed94)=5;barrier();
}
void cache() {
    reg(0xe000ef50)=0;barrier(); // invalidate I-cache
    reg(0xe000ed84)=0;barrier();
    auto ccsidr=reg(0xe000ed80);
    unsigned sets=(ccsidr>>13)&0x7fffu,ways=(ccsidr>>3)&0x3ff;
    for(unsigned set=0;set<=sets;++set) for(unsigned way=0;way<=ways;++way)
        reg(0xe000ef60)=(set<<5)|(way<<30);
    barrier();
    reg(0xe000ed14)|=(3u<<16);barrier();
}
}

extern "C" [[noreturn]] void Boot() {
    asm volatile("cpsid i");
    clockTree();dram();regions();enableStorage();
    if(!storageID() || !wait(reg(QSPI,8),32,0)) fault();
    // 0x0B, 24-bit address, 8 dummy clocks, single-line read. No QE writes.
    reg(QSPI,0x0c)=0x1b;
    reg(QSPI,0x14)=0x0bu|(1u<<8)|(1u<<10)|(2u<<12)|(8u<<18)|(1u<<24)|(3u<<26);
    barrier();
    auto* header=reinterpret_cast<volatile const uint32_t*>(Image);
    uint32_t length=header[1];
    if(header[0]!=0x37435241u || length<64 || length>ImageEnd-Image-16 || (length&3u) || header[3]!=~length) fault();
    auto* ram=reinterpret_cast<volatile uint32_t*>(SDRAM);
    uint32_t sum=0;
    for(unsigned i=0;i<length/4;++i) {
        uint32_t word=header[4+i];ram[i]=word;sum+=word;
    }
    barrier();
    if(sum!=header[2] || ram[0]!=StackEnd || !(ram[1]&1) || ram[1]<SDRAM || ram[1]>=SDRAM+length) fault();
    reg(0xe000ed08)=SDRAM;
    cache();
    asm volatile("msr msp, %0\nbx %1"::"r"(ram[0]),"r"(ram[1]):"memory");
    __builtin_unreachable();
}
__attribute__((section(".vectors"),used)) static const void* const bootVectors[]={
    reinterpret_cast<const void*>(0x20020000u),reinterpret_cast<const void*>(Boot),
    reinterpret_cast<const void*>(fault),reinterpret_cast<const void*>(fault)
};
