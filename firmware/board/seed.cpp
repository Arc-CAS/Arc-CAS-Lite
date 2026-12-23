#include "h750.hpp"
#include "keys.hpp"
#include "raster.hpp"
namespace arc { Str evaluateGiac(const Str&); }
extern "C" [[noreturn]] void platformFault(unsigned);
namespace {
using namespace seed;
using namespace arc;
constexpr Pin rows[]={{1,6},{1,7},{0,3},{1,1},{0,7},{0,6},{2,1},{2,4}};
constexpr Pin columns[]={{1,12},{2,11},{2,10},{2,9},{2,8},{3,2},{2,12}};
constexpr Pin cs{6,10},dc{1,8},reset{1,9};
volatile uint32_t milliseconds=0;
volatile bool working=false,cancelled=false;
volatile unsigned started=0;
App device;

void sleepMs(unsigned ms) {
    unsigned start=milliseconds;
    while(milliseconds-start<ms) asm volatile("wfi");
}
int scan() {
    int code=-1;
    for(int r=0;r<count(rows);++r) {
        rows[r].out(false);
        delayCycles(42);
        for(int c=0;c<count(columns);++c) if(!columns[c].read()) {
            if(code>=0) {rows[r].out(true);return -1;}
            code=7*r+c;
        }
        rows[r].out(true);
    }
    return code;
}
void setupKeys() {
    for(auto pin:columns) pin.mode(0,1);
    for(auto pin:rows) {
        pin.out(true);
        reg(pin.base(),4)|=1u<<pin.no; // open drain, unsampled rows float
        pin.mode(1);
    }
}
Str scanKey() {
    static int candidate=-1,stable=-1;
    static uint32_t change=0,repeat=0;
    int sample=scan();
    unsigned now=milliseconds;
    if(candidate!=sample) {change=now;candidate=sample;return {};}
    if(now-change<16) return {};
    if(stable==candidate) {
        if(stable<0 || int32_t(now-repeat)<0) return {};
        auto key=keyCommand(device,stable);
        if(!arrow(key) && key!="delete") return {};
        repeat=now+95;
        return key;
    }
    stable=candidate;repeat=now+430;
    return keyCommand(device,stable);
}

void transferScreen(const uint8_t* bytes,unsigned size) {
    if(!size) return;
    reg(SPI1,4)=size;
    reg(SPI1)=(1u<<12)|1u;
    reg(SPI1)|=1u<<9;
    auto* fifo=reinterpret_cast<volatile uint8_t*>(SPI1+0x20);
    while(size--) {
        if(!wait(reg(SPI1,0x14),2,2,200000)) platformFault(8);
        *fifo=*bytes++;
    }
    if(!wait(reg(SPI1,0x14),8,8,200000)) platformFault(9);
    reg(SPI1,0x18)=0xff8u;
    reg(SPI1)=1u<<12;
}
void command(uint8_t instruction,std::initializer_list<uint8_t> data={}) {
    cs.out(false);dc.out(false);
    transferScreen(&instruction,1);
    dc.out(true);transferScreen(data.begin(),data.size());
    cs.out(true);
}
void setupScreen() {
    reg(RCC,0xf0)|=1u<<12;
    reg(RCC,0x98)|=1u<<12;reg(RCC,0x98)&=~(1u<<12);
    barrier();
    cs.out(true);dc.out(true);reset.out(true);
    cs.mode(1);dc.mode(1);reset.mode(1);
    Pin{6,11}.mode(2,0,5);Pin{1,5}.mode(2,0,5);
    // SPI1 kernel PLL1Q = 80 MHz, divide by 8. 4-wire SPI, MSB first.
    reg(SPI1,8)=(2u<<28)|7;
    reg(SPI1,12)=(1u<<31)|(1u<<26)|(1u<<22)|(1u<<17);
    reg(SPI1)=1u<<12;
    reset.out(false);sleepMs(25);reset.out(true);sleepMs(125);
    command(0x01);sleepMs(125);
    command(0x28);command(0x36,{0x28});command(0x3a,{0x55});
    command(0xb1,{0,0x1b});command(0xb6,{0x0a,0x82,0x27});
    command(0x11);sleepMs(120);command(0x29);
}
void setWindow(Rect r,const uint16_t* source) {
    auto range=[](uint8_t cmd,int a,int b) {
        command(cmd,{uint8_t(a>>8),uint8_t(a),uint8_t(b>>8),uint8_t(b)});
    };
    range(0x2a,r.x,r.right()-1);range(0x2b,r.y,r.bottom()-1);
    uint8_t ram=0x2c;
    cs.out(false);dc.out(false);transferScreen(&ram,1);dc.out(true);
    uint8_t block[LcdW*8*2];unsigned n=0;
    for(int y=0;y<r.h;++y) {
        for(int x=0;x<r.w;++x) {uint16_t p=source[x];block[n++]=p>>8;block[n++]=uint8_t(p);}
        source+=LcdW;
    }
    transferScreen(block,n);cs.out(true);
}
void present(const Surface& g) {
    // Two 150 KiB buffers outside the Giac heap. Only changed bands are sent.
    static uint16_t* next=reinterpret_cast<uint16_t*>(SDRAM+0x1000000);
    static uint16_t* old=next+LcdPixels;
    static bool first=true;
    Raster{next}.draw(g);
    presentChanges(first?nullptr:old,next,setWindow);first=false;
    std::swap(old,next);
}
bool hardware(Registry& r){r.readKey=scanKey;r.present=present;return true;}
const Plugin driver{"seed-panel",1,"platform notation",hardware};
}
extern "C" void platformInit() {
    // The internal boot stage established the clock tree, MPU and SDRAM.
    reg(0xe000ed08)=SDRAM;
    reg(RCC,0xe0)|=0x1ff;
    reg(0xe000e014)=400000-1;
    reg(0xe000e018)=0;
    reg(0xe000e010)=7;
    barrier();
}
extern "C" unsigned arcMilliseconds(){return milliseconds;}
extern "C" bool arcCancelled(){return working && cancelled;}
extern "C" void SysTick_Handler() {
    ++milliseconds;
    if(working && !cancelled && (milliseconds&15)==0) {
        if(milliseconds-started>=18000 || scan()==13) cancelled=true;
    }
}
extern "C" [[noreturn]] void platformFault(unsigned reason) {
    // Retain a diagnostic in DTCM for an attached SWD debugger.
    asm volatile("cpsid i");
    reg(0x2001fffcu)=0xa7c00000u|reason;
    for(;;) asm volatile("wfi");
}
extern "C" void firmwareMain() {
    setupKeys();setupScreen();
    if(!device.init({evaluateGiac,arcCancelled}) || !device.install(driver)) platformFault(6);
    auto render=[](){device.paint(LcdW,LcdH);device.plugins.present(device.g);};
    render();
    uint32_t toast=0;
    for(;;) {
        auto key=device.plugins.readKey();
        if(!key.empty()) {
            cancelled=false;started=milliseconds;working=true;
            device.press(key);
            working=false;
            if(cancelled) device.say("已停止计算",true);
            render();toast=milliseconds;
        } else if(!device.notice.empty() && milliseconds-toast>3500) {
            device.notice.clear();render();
        }
        asm volatile("wfi");
    }
}
