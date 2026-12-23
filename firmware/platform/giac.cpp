#include "base.hpp"
#include "config.h"
#include "giacPCH.h"
#include "kdisplay.h"

extern "C" bool arcCancelled();
extern "C" unsigned arcMilliseconds();
extern "C" char _heap_start, _heap_end;

// KhiCAS has references to its original OS even in its static lexer table.
// Expose cancellation and time, decline all console/filesystem/graphics I/O.
// None of these OS calls are calculator operations or reachable by user syntax.
extern "C" {
short exam_mode=0, nspire_exam_mode=0;
unsigned _heap_size=0;
void* _heap_base=&_heap_start;
void* _heap_ptr=&_heap_start;
void GetKey(int* key){if(key) *key=-1;}
int inexammode(){return 0;}
int back_key_pressed(){return arcCancelled();}
void enable_back_interrupt(){}
void disable_back_interrupt(){}
double millis(){return arcMilliseconds();}
int file_exists(const char*){return 0;}
const char* read_file(const char*){return nullptr;}
int getkey(int){return -1;}
int select_item(const char**,const char*,bool){return -1;}
void sync_screen(){}
void numworks_wait_1ms(int){}
void numworks_hide_graph(){}
void numworks_set_pixel(int,int,int){}
int numworks_get_pixel(int,int){return -1;}
void numworks_fill_rect(int,int,int,int,int){}
int numworks_draw_string(int,int,int,int,const char*,int){return -1;}
int numworks_draw_string_small(int,int,int,int,const char*,int){return -1;}
}
int lang=0;
short nspirelua=0;
bool warn_nr=false;
const char* gettext(const char* text){return text;}
namespace xcas {
tableur* sheetptr=nullptr;
int dconsole_mode=0;
void dConsolePut(const char*){}
int console_main(const giac::context*,const char*){return -1;}
int displaygraph(const giac::gen&,const giac::gen&,const giac::context*){return -1;}
int displaylogo(){return -1;}
giac::gen eqw(const giac::gen&,bool,const giac::context*){return giac::undef;}
void save_session(const giac::context*){}
bool textedit(char*,int,bool,const giac::context*,const char*){return false;}
}
namespace giac {
int inputline(const char*,const char*,std::string&,bool,int,const context*){return -1;}
int showCatalog(char*,int,int,const context*){return -1;}
gen select_var(const context*){return undef;}
}

namespace arc {
Str evaluateGiac(const Str& packet) {
    // Keep one context per device, skip the interactive shell, filesystem and
    // history queues. The firmware owns its exact values and bounded history.
    _heap_size=uintptr_t(&_heap_end)-uintptr_t(&_heap_start);
    giac::stack_check_init(320*1024);
    static giac::context context;
    giac::secure_run=true;
    giac::python_compat(0,&context);
    giac::xcas_mode(0,&context);
    giac::angle_radian(true,&context);
    static bool configured=false;
    if(!configured) {giac::decimal_digits(12,&context);configured=true;}
    giac::LIST_SIZE_LIMIT=12000;
    giac::FACTORIAL_SIZE_LIMIT=1000;
    giac::MPZ_MAXLOG2=30000;
    giac::ctrl_c=giac::interrupted=false;
    giac::gen input(packet,&context);
    auto result=input.eval(1,&context);
    if(giac::ctrl_c || giac::interrupted) return {};
    return result.print(&context);
}
}
