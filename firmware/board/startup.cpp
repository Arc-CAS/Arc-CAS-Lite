#include <cstdint>
#include <cstddef>
#include <cerrno>
#include <sys/stat.h>

extern "C" {
extern uint32_t _stack_base, _estack, _sidata, _sdata, _edata, _sbss, _ebss, _heap_start, _heap_end;
void __libc_init_array();
void platformInit();
void firmwareMain();
void SysTick_Handler();
void platformFault(unsigned reason) __attribute__((noreturn));
void Default_Handler() { platformFault(1); }
void Reset_Handler() {
    asm volatile("cpsid i");
    *reinterpret_cast<volatile uint32_t*>(0xe000ed88) |= 15U<<20; // CP10 + CP11
    asm volatile("dsb\nisb" ::: "memory");
    // External RAM must be ready before .data, .bss, newlib or C++ initialization.
    platformInit();
    auto src=&_sidata;
    for(auto dst=&_sdata;dst<&_edata;) *dst++=*src++;
    for(auto dst=&_sbss;dst<&_ebss;) *dst++=0;
    __libc_init_array();
    asm volatile("cpsie i");
    firmwareMain();
    platformFault(2);
}
using Handler = void(*)();
__attribute__((used,section(".vectors")))
const Handler vectors[16]={
    reinterpret_cast<Handler>(&_estack), Reset_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, nullptr, nullptr, nullptr, nullptr,
    Default_Handler, Default_Handler, nullptr, Default_Handler, SysTick_Handler
};

void _init() {}
void _fini() {}
void _exit(int) { platformFault(3); }
void __cxa_pure_virtual() { platformFault(4); }
void* __dso_handle;
static uintptr_t tip=(uintptr_t)&_heap_start,peak=0;
unsigned arcHeapPeak() {return peak;}
void* _sbrk(ptrdiff_t delta) {
    uintptr_t base=tip;
    if((delta>0 && size_t(delta)>(uintptr_t)&_heap_end-tip) ||
       (delta<0 && size_t(0)-size_t(delta)>tip-(uintptr_t)&_heap_start)) {
        errno=ENOMEM;
        return reinterpret_cast<void*>(-1);
    }
    tip+=delta;
    if(tip-uintptr_t(&_heap_start)>peak) peak=tip-uintptr_t(&_heap_start);
    return reinterpret_cast<void*>(base);
}
int _write(int fd,const char*,int n) { return fd==1||fd==2?n:-1; }
int _read(int,char*,int) {return 0;}
int _close(int) {return -1;}
int _isatty(int) {return 1;}
int _lseek(int,int,int) {return -1;}
int _fstat(int,struct stat* st) {st->st_mode=S_IFCHR;return 0;}
int _open(const char*,int,...) {errno=ENOSYS;return -1;}
int _stat(const char*,struct stat*) {errno=ENOENT;return -1;}
int _unlink(const char*) {errno=ENOSYS;return -1;}
long _times(void*) {return -1;}
int _getpid() {return 1;}
int _kill(int,int) {return -1;}
}
