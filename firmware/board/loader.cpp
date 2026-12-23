// STM32CubeProgrammer external loader ABI, executed from AXI SRAM by ST-LINK.
// Deliberately excludes the first 256 KiB and exposes no MassErase function.
#include "h750.hpp"
using namespace seed;
namespace {
struct Sector {uint32_t count,bytes;};
struct Device {
    char name[100];
    uint16_t type;
    uint32_t base,size,page;
    uint8_t erased;
    Sector sectors[10];
};
bool ready() {
    uint8_t status=1;
    for(unsigned retry=0;retry<1000000;++retry) {
        if(!transfer(5,0,&status,1,true)) return false;
        if(!(status&1)) return true;
    }
    return false;
}
bool writeEnable() {
    uint8_t status=0;
    return ready() && transfer(6) && transfer(5,0,&status,1,true) && (status&2);
}
bool valid(uint32_t address,uint32_t bytes) {
    return address>=Image && address<ImageEnd && bytes && bytes<=ImageEnd-address;
}
}
extern "C" {
__attribute__((section(".Dev_info"),used)) extern const Device StorageInfo={
    "Arc Lite - Daisy Seed2 DFM - IS25LP064A (application only)",7,Image,ImageEnd-Image,256,0xff,
    {{124,65536},{0,0}}
};
__attribute__((used)) int Init() {
    enableStorage();
    return storageID() && ready();
}
__attribute__((used)) int SectorErase(uint32_t start,uint32_t end) {
    if(end<start || start<Image || end>=ImageEnd) return 0;
    for(uint32_t sector=start&~65535u;sector<=end;sector+=65536u) {
        if(!writeEnable() || !transfer(0xd8,sector) || !ready()) return 0;
    }
    return 1;
}
__attribute__((used)) int Write(uint32_t address,uint32_t bytes,uint8_t* source) {
    if(!source || !valid(address,bytes)) return 0;
    while(bytes) {
        unsigned n=256-(address&255);
        if(n>bytes) n=bytes;
        if(!writeEnable() || !transfer(2,address,source,n) || !ready()) return 0;
        uint8_t readback[256];
        if(!transfer(3,address,readback,n,true)) return 0;
        for(unsigned j=0;j<n;++j) if(readback[j]!=source[j]) return 0;
        address+=n;bytes-=n;source+=n;
    }
    return 1;
}
__attribute__((used)) int Read(uint32_t address,uint32_t bytes,uint8_t* destination) {
    return destination && valid(address,bytes) && ready() && transfer(3,address,destination,bytes,true);
}
}
