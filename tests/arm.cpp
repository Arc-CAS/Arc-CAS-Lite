#include "sheet.hpp"
#include "keys.hpp"
#include "raster.hpp"
namespace arc { Str evaluateGiac(const Str&); }
static int semi(int op, const void* ptr) {
    register int code asm("r0") = op;
    register const void* data asm("r1") = ptr;
    asm volatile("bkpt 0xab":"+r"(code):"r"(data):"memory");
    return code;
}
static void print(const char* s) {semi(4,s);}
static uint16_t pixel[arc::LcdPixels+2],changed[arc::LcdPixels];
static unsigned pixelsSent=0;
static void captureBand(arc::Rect r,const uint16_t* data) {
    if(r.h>8 || r.x<0 || r.y<0 || r.right()>arc::LcdW || r.bottom()>arc::LcdH ||
       data!=changed+r.y*arc::LcdW+r.x) pixelsSent=arc::LcdPixels;
    pixelsSent+=r.w*r.h;
}
static void snapshot(arc::App& a,const char* path) {
    constexpr size_t length=arc::LcdPixels;
    pixel[0]=pixel[length+1]=0x1234;
    arc::Raster{pixel+1}.draw(a.g);
    if(pixel[0]!=0x1234 || pixel[length+1]!=0x1234) {print("RASTER OVERFLOW\n");return;}
    unsigned params[]={uintptr_t(path),5,strlen(path)};
    int handle=semi(1,params);
    if(handle<0) {print("OPEN FAILED\n");return;}
    unsigned packet[]={unsigned(handle),uintptr_t(pixel+1),length*2};
    if(semi(5,packet)) print("WRITE FAILED\n");
    semi(2,&handle);
}
extern "C" unsigned arcHeapPeak();
extern "C" unsigned _stack_base, _estack;
extern "C" void platformInit() {
    uintptr_t msp;
    asm volatile("mrs %0, msp":"=r"(msp));
    for(auto* p=&_stack_base;uintptr_t(p)+256<msp;++p) *p=0xa57cd621u;
}
extern "C" bool arcCancelled(){return false;}
extern "C" unsigned arcMilliseconds(){return 0;}
extern "C" void SysTick_Handler() {}
extern "C" [[noreturn]] void platformFault(unsigned n) {
    char label[]="FAULT 00\n";
    label[6]+=n/10;label[7]+=n%10;
    print(label);
    unsigned args[]={0x20026,n};
    semi(0x20,args);
    for(;;){}
}
extern "C" void firmwareMain() {
    print("Arc Cortex-M7\n");
    arc::Engine engine;
    engine.port.evaluate=arc::evaluateGiac;
    engine.opts.complex=true;
    auto run=[&](const arc::Str& s){
        print(s.c_str());print(" = ");
        auto result=engine.run(s);
        print(result?result.value.exact.c_str():result.error.c_str()); print("\n");
    };
    for(auto& task:arc::Tasks) run(arc::taskCall(task,arc::split(task.example,'|')));
    engine.opts.complex=false;
    for(auto s:{"0.1+0.2","a:=x^2","assume(x,positive)","diff(a,x)","a-x^2","solve(a=4,x)","clear(x)","solve(a=4,x)","f(x):=x^2+1","f(3)","f'(3)","sqrt(-1)","1/0","sqrt(8)","phys(c)","phys(NA)","phys(h)","matrix([1,2;3,4])"}) run(s);
    arc::Graph graph;
    if(graph.draw(engine,{"sin(x)","x+2"},100)) {
        print("plot ok\n");
        if(graph.analyze(engine,arc::Analysis::Intersection,0,1))
            for(auto& p:graph.points) {print(p.horizontal.exact.c_str());print("\n");}
        else {print(graph.error.c_str());print("\n");}
    } else {print(graph.error.c_str());print("\n");}
    arc::Sheet sheet;
    sheet.paste("1\t3\n2\t5\n3\t7\n4\t9");
    for(int task=0;task<10;++task) {
        print(arc::number(task).c_str());print(": ");
        if(sheet.analyze(engine,task))for(auto& m:sheet.report.metrics){
            print(m.label.c_str());print("=");print(m.value.exact.c_str());print(" ");
        }else print(sheet.error.c_str());
        print("\n");
    }
    for(auto s:{"int(1/x,x,-1,1)","int(1/sqrt(x),x,0,1)","root(-27,3)","solve(x/x=1,x)","solve(sqrt(x)^2=x,x)","solve(ln(x)=ln(x),x)","assume(x,positive)","f(x):=sqrt(x^2)","f(-3)","clear(x)","g(x):=x/x","g(0)","0.1+0.2"}) run(s);
    engine.opts.precision=32;
    run("nsolve(x^3-x-2,x,1)");
    engine.opts.precision=24;
    arc::Grid large;
    large.frequency=true;
    for(int i=1;i<=160;++i)
        large.rows.push_back({arc::number(i),"2*X"+arc::number(i)+"+1","2"});
    if(!sheet.commit(large) || !sheet.analyze(engine,0) || sheet.report.metrics[1].value.exact!="161/2" ||
       !sheet.analyze(engine,3) || sheet.report.metrics[1].value.exact!="1" ||
       sheet.report.metrics[2].value.exact!="2") platformFault(15);
    print("160 rows + weights OK\n");
    engine.reset();
    for(auto s:{"assume(x,nonzero)","solve(x=0,x)","clear(x)","solve(sin(x)=0,x)","solve(x!=0,x)"}) run(s);
    arc::App a;
    if(!a.init({arc::evaluateGiac})) platformFault(5);
    auto draw=[&](){a.paint(320,240);};
    auto panel=[&](int id){a.press(arc::keyCommand(a,id));draw();};
    draw();snapshot(a,"build/mps2/home.rgb");
    panel(0);snapshot(a,"build/mps2/cas.rgb");
    panel(1);snapshot(a,"build/mps2/templates.rgb");
    panel(13);panel(0);snapshot(a,"build/mps2/catalog.rgb");
    panel(50);panel(17);panel(2);snapshot(a,"build/mps2/guide.rgb");
    panel(17);panel(17);snapshot(a,"build/mps2/result.rgb");
    if(a.history.empty() || a.history.back().result.exact!="[2,3]") platformFault(7);
    for(int i=1;i<=7;++i) {
        a.press("txt:"+arc::number(i));a.press("txt:*");a.press("txt:7");a.press("exec");draw();
    }
    int visible=0;
    for(auto& hit:a.g.targets) if(arc::starts(hit.key,"reuse:")) ++visible;
    if(visible!=3) platformFault(19);
    snapshot(a,"build/mps2/records.rgb");
    if(a.tape.marks.empty() || a.tape.marks.size()>256) platformFault(20);
    panel(49); // type 1, same height as the empty input
    arc::Raster{changed}.draw(a.g);
    arc::presentChanges(pixel+1,changed,captureBand);
    if(pixelsSent==0 || pixelsSent>arc::LcdPixels/6) platformFault(21);
    print("Changed pixels = ");print(arc::number(pixelsSent).c_str());print("\n");
    pixelsSent=0;
    arc::presentChanges(changed,changed,captureBand);
    if(pixelsSent) platformFault(22);
    panel(34); // AC
    panel(2);panel(17);
    snapshot(a,"build/mps2/constants.rgb");
    panel(51);panel(10);
    snapshot(a,"build/mps2/constants-focus.rgb");
    panel(13);panel(13);panel(13);
    panel(6);panel(3);snapshot(a,"build/mps2/settings.rgb");
    panel(17);
    if(a.page()!="choices") platformFault(23);
    panel(20);snapshot(a,"build/mps2/choices.rgb");panel(13);
    if(a.cas.opts.linear) platformFault(24);
    panel(44);snapshot(a,"build/mps2/precision.rgb");panel(13);
    if(a.page()!="settings") platformFault(28);
    panel(44);panel(36); // 显示有效位数，选择第八项
    auto many=a.cas.run("1/3",false);
    if(!many || many.value.approx!="0."+arc::Str(50,'3')) platformFault(29);
    panel(44);panel(42); // 第四项恢复 12 位
    panel(49);panel(50);if(!a.cas.opts.linear) platformFault(25);
    panel(49);panel(49);if(a.cas.opts.linear) platformFault(26);
    panel(6);panel(0);
    if(a.cas.opts.digits!=12) platformFault(30);
    for(auto pair:{std::make_pair("2/6","build/mps2/fraction.rgb"),
                   std::make_pair("integrate(sin(x),x,0,pi)","build/mps2/integral.rgb"),
                   std::make_pair("diff(x^3,x,2)","build/mps2/derivative.rgb"),
                   std::make_pair("sum(k^2,k,1,10)","build/mps2/summation.rgb")}) {
        a.input.load(pair.first,false);draw();
        if(a.g.editBox.h<44) platformFault(27);
        snapshot(a,pair.second);
    }
    a.input.clear(false);
    panel(6);panel(1);panel(3);panel(1);panel(3);panel(0);snapshot(a,"build/mps2/plot.rgb");
    panel(5);panel(51);snapshot(a,"build/mps2/intersection.rgb");
    if(a.graph.points.empty()) platformFault(8);
    panel(6);panel(2);panel(2);panel(17);snapshot(a,"build/mps2/stats.rgb");
    panel(1);panel(17);panel(5);snapshot(a,"build/mps2/chart.rgb");
    if(a.page()!="chart") platformFault(9);
    for(int key:{6,0,2,49,49,51,17}) panel(key);
    if(a.cas.state.ans.exact!="299792458") platformFault(16);
    panel(6);panel(0);
    auto root=a.cas.run("nsolve(x^2=2,x,1)");
    auto difference=a.cas.run("Ans^2-2");
    print("sqrt(2)^2 residual ");print(difference.value.raw.c_str());print("\n");
    double residual;
    if(!root || !difference || !arc::real(difference.value.raw,residual) || std::abs(residual)>1e-21)
        platformFault(17);
    for(auto bad:{"det([1,2,3;4,5,6])","dot([1,2],[3])","nCr(-3,2)","mod(0,0)","2^(10000+1)"})
        if(a.cas.run(bad)) platformFault(18);
    for(auto& c:arc::Constants) {
        auto result=engine.run(arc::Str("phys(")+c.key+")",false);
        if(!result || result.value.exact.empty()) platformFault(10);
    }
    arc::Registry plugins;
    auto never=[](arc::Registry&){return false;};
    const arc::Plugin wrong{"foreign",2,"",never},missing{"missing",1,"unknown",never};
    if(plugins.use(wrong) || plugins.use(missing) || !plugins.plugins.empty()) platformFault(11);
    if(!arc::registerBuiltins(plugins,{arc::evaluateGiac},false) || plugins.find("statistics") ||
       plugins.routes.back().id!="settings" || plugins.use(plugins.plugins.front())) platformFault(12);
    const arc::Plugin extra{"example",1,"giac",[](arc::Registry& r) {
        return r.addOperation({"average",1,1,[](const arc::Strings& args){return "mean("+args[0]+")";}});
    }};
    if(!a.install(extra) || a.cas.run("average([2,4,9])").value.exact!="5" ||
        a.cas.run("average(1,2)") || a.cas.run("average:=4")) platformFault(14);
    auto state=a.plugins.save(a);
    arc::App fresh;
    if(!fresh.init({arc::evaluateGiac}) || !fresh.plugins.restore(fresh,state) ||
       fresh.history.size()!=a.history.size() || fresh.sheet.rows!=a.sheet.rows) platformFault(13);
    // Exercise the display projection against the actual embedded library.
    a.go("cas");draw();
    for(int i=0;i<2;++i) {
        panel(4);panel(3);panel(17);
        if(!a.history.empty() || a.page()!="cas") platformFault(31);
        a.input.load("solve(sin(x)=0,x)",false);
        a.press("exec");draw();
        if(a.history.size()!=1 || arc::displayValue(a.history[0].result,false)!="[n_0*pi]" ||
           a.history[0].result.raw!=a.cas.state.ans.raw) platformFault(32);
        int axis=-1,sz=0;bool lower=false,pi=false;
        for(auto& cmd:a.g.commands) {
            if(cmd.type!=arc::Paint::Text) continue;
            if(cmd.text=="×" || cmd.text=="*" || cmd.text=="_") platformFault(33);
            if(cmd.text=="n") {axis=cmd.box.y;sz=cmd.box.h;}
            if(cmd.text=="0" && axis>=0 && cmd.box.y>axis && cmd.box.h<sz) lower=true;
            if(cmd.text=="π") pi=true;
        }
        if(!lower || !pi) platformFault(34);
    }
    a.input.load("2*x_12*pi+sin(x)*cos(x)",false);draw();
    snapshot(a,"build/mps2/indices.rgb");
    a.press("f3");draw();
    bool title=false,hint=false;
    for(auto& cmd:a.g.commands) {
        if(cmd.text=="科学常数" && cmd.font==arc::Bold && cmd.box.h==14) title=true;
        if(cmd.ink==arc::ink::hint && cmd.font==arc::Regular && cmd.box.h==11) hint=true;
    }
    if(!title || !hint) platformFault(35);
    snapshot(a,"build/mps2/variables.rgb");
    panel(13);a.input.clear(false);
    for(char c:arc::Str("2*x_12^2")) a.input.type(arc::Str(1,c),true);
    if(a.input.source()!="2*x_12^2") platformFault(36);
    panel(17);
    if(a.cas.state.ans.exact!="2*x_12^2") platformFault(37);
    print("Display projection OK\n");
    auto* p=&_stack_base;
    while(p<&_estack && *p==0xa57cd621u) ++p;
    print("Stack high-water = ");print(arc::number(uintptr_t(&_estack)-uintptr_t(p)).c_str());print("\n");
    print("Heap high-water = ");print(arc::number(arcHeapPeak()).c_str());print("\n");
    print("END\n");
    unsigned args[]={0x20026,0};
    semi(0x20,args);
}
