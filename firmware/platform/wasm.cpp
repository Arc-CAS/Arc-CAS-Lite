#include "app.hpp"

#define EXPOSE(name) extern "C" __attribute__((export_name(#name)))
extern "C" __attribute__((import_module("arc"),import_name("giac")))
int arc_eval(const char*,int,char*,int);

namespace {
using namespace arc;
char buffer[MaxRequest+128];
Str answer;
Str wasmEval(const Str& packet) {
    int n=arc_eval(packet.data(),count(packet),buffer,MaxRequest);
    return n>=0 && n<=MaxRequest?Str(buffer,n):Str();
}
App device;
}

EXPOSE(input) char* input() {return buffer;}
EXPOSE(evaluate) const char* evaluate(int bytes) {
    if(bytes<0 || bytes>MaxInput) return "!输入最多 4096 字节";
    if(!device.cas.port.evaluate) device.init({wasmEval},true);
    auto result=device.cas.run(Str(buffer,bytes));
    answer=result?"="+result.value.exact+"\n"+result.value.approx:"!"+result.error;
    return answer.c_str();
}

namespace {
Str quoted(const Str& text) {
    Str result="\"";
    for(unsigned char ch:text) {
        if(ch=='\\' || ch=='"') result+='\\';
        if(ch<32) {char code[8];std::snprintf(code,sizeof code,"\\u%04x",ch);result+=code;}
        else result+=char(ch);
    }
    result+="\"";return result;
}
Str rect(Rect box) {return number(box.x)+","+number(box.y)+","+number(box.w)+","+number(box.h);}
Str flag(bool value){return value?"true":"false";}
Str coordinates(const Cursor& c) {
    Strings path;
    for(int i:c.path) path.push_back(number(i));
    return "["+list(path)+","+number(c.pos)+"]";
}
Str describe(App& a) {
    auto& g=a.g;auto* field=a.field();
    Str data="{\"page\":"+quoted(a.page())+",\"route\":"+quoted(a.route)+",\"layer\":"+quoted(a.layer);
    data+=",\"editing\":"+flag(field)+",\"matrix\":"+flag(field && field->matrix())+
        ",\"linear\":"+flag(a.cas.opts.linear)+",\"expert\":"+flag(a.cas.opts.expert)+
        ",\"ime\":"+flag(a.cas.opts.ime)+",\"notice\":"+quoted(a.notice)+",\"warning\":"+flag(a.warning);
    data+=",\"host\":"+quoted(a.hostRequest)+",\"width\":"+number(g.width)+",\"height\":"+number(g.height);
    data+=",\"draft\":"+quoted(field?field->source():"")+",\"cursor\":"+coordinates(field?static_cast<const Cursor&>(*field):Cursor{});
    data+=",\"selected\":"+quoted(field?field->selected():"")+",\"clipboard\":"+quoted(a.clipboard);
    data+=",\"last\":"+quoted(a.history.empty()?"":displayValue(a.history.back().result,a.cas.opts.approximate || a.preview>=0));
    data+=",\"ans\":"+quoted(a.cas.state.ans.exact)+",\"memory\":"+quoted(a.cas.state.memory.exact);
    data+=",\"count\":"+number(count(a.history))+",\"degree\":"+flag(a.cas.opts.degree)+",\"approx\":"+flag(a.cas.opts.approximate);
    data+=",\"lowPower\":"+flag(a.cas.opts.lowPower);
    data+=",\"tracing\":"+flag(a.tracing)+",\"points\":"+number(count(a.graph.points));
    data+=",\"commands\":[";
    bool first=true;
    for(auto& cmd:g.commands) {
        if(!first) data+=',';
        first=false;
        data+="["+number(static_cast<int>(cmd.type))+","+rect(cmd.box)+","+number(int(cmd.ink))+","+number(cmd.radius);
        if(cmd.type==Paint::Line && cmd.font) data+=","+number(cmd.font);
        if(cmd.type==Paint::Text) data+=","+number(cmd.font)+","+quoted(cmd.text);
        data+="]";
    }
    data+="],\"targets\":[";
    first=true;
    for(auto& t:g.targets) {
        if(!first) data+=',';
        first=false;
        data+="["+rect(t.box)+","+quoted(t.key)+","+quoted(t.label)+","+number(t.state)+"]";
    }
    data+="]}";
    return data;
}
Str transfer;
}
EXPOSE(init) int init(int withStats) {
    if(device.cas.port.evaluate) return 1;
    return device.init({wasmEval},true,withStats!=0);
}
EXPOSE(event) const char* event(int bytes,int x,int y,int flags,int width,int height,int panel,int fromX,int fromY) {
    if(bytes<0 || bytes>65536 || !device.cas.port.evaluate) return "";
    Str key(buffer,bytes);
    device.hostRequest.clear();
    device.panel=Panel(clamp(panel,0,4));
    device.expanded=device.panel==Panel::App;
    if(key=="@tap") device.tap(x,y,flags);
    else if(key=="@drag") device.drag(x,y,fromX,fromY);
    else if(!key.empty()) device.press(key,flags&1,flags&2);
    device.paint(width,height);
    answer=describe(device);
    return answer.c_str();
}
EXPOSE(state) const char* state() {
    transfer=device.plugins.save(device);
    return transfer.c_str();
}
EXPOSE(chunk) void chunk(int bytes,int first) {
    if(first) transfer.clear();
    if(bytes>0 && bytes<=65536 && transfer.size()+bytes<=2*1024*1024) transfer.append(buffer,bytes);
}
EXPOSE(restore) int restore() { return device.plugins.restore(device,transfer); }
EXPOSE(templates) const char* templates() {
    answer="[";
    for(auto& tpl:Templates) {
        if(answer.size()>1) answer+=",";
        answer+="["+quoted(tpl.id)+","+quoted(tpl.label)+"]";
    }
    answer+="]";return answer.c_str();
}

EXPOSE(reconnect) int reconnect() {
    // All stored functions and variables use exact, self-contained expressions.
    // The only ambient Giac settings are the domain and explicit assumptions.
    Engine fresh;
    fresh.port=device.cas.port;
    fresh.ask("complex_mode("+number(device.cas.opts.complex)+")");
    for(auto& a:device.cas.state.assumptions)
        if(!fresh.assume(a.name,a.flag)) return 0;
    return fresh.error.empty();
}
