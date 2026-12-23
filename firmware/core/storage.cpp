#include "app.hpp"

namespace arc {
namespace {
// A field is "decimal UTF-8 length / bytes". There are no addresses, executed
// commands or serialized C++ objects in persistent state.
struct Writer {
    Str data="ArcLite/1/";
    void put(const Str& s) {data+=number(count(s))+"/"+s;}
    void put(int n){put(number(n));}
    void value(const Value& v) {
        put(v.raw);put(v.exact);put(v.approx);put(v.numeric);put(v.echo);
    }
    void draft(const Editor& e) {
        auto state=e.snapshot();
        put(state.wire);put(state.pos);put(state.anchor+1);put(state.linear);
        put(count(state.path));for(int i:state.path) put(i);
    }
};
struct Reader {
    const Str& data;
    size_t pos=10;
    bool valid=true;
    Str get(int max=MaxValue) {
        if(!valid || pos>=data.size()) {valid=false;return {};}
        size_t mark=data.find('/',pos);
        if(mark==Str::npos || mark-pos>7) {valid=false;return {};}
        int n=natural(data.substr(pos,mark-pos),max);
        pos=mark+1;
        if(n<0 || pos+n>data.size()) {valid=false;return {};}
        pos+=n;
        return data.substr(pos-n,n);
    }
    int read(int high,int low=0) {
        int n=natural(get(8),high);
        if(n<low) {valid=false;return low;}
        return n;
    }
    bool flag(){return read(1)!=0;}
    Value value(bool reuse=true) {
        Value v;
        v.raw=get();v.exact=get();v.approx=get();v.numeric=flag();v.echo=flag();
        if(reuse && !v.raw.empty() && !reusable(v.raw)) valid=false;
        return v;
    }
    void draft(Editor& e) {
        EditState s;
        s.wire=get(3*MaxInput);s.pos=read(MaxInput);s.anchor=read(MaxInput+1)-1;s.linear=flag();
        int n=read(2*MaxDepth);
        for(int i=0;i<n;++i) s.path.push_back(read(MaxInput));
        if(!e.restore(s)) valid=false;
    }
};
constexpr int MaxSnapshot=2*1024*1024;
}
Str saveApp(const App& a) {
    Writer w;auto& o=a.cas.opts;auto& s=a.cas.state;
    for(auto flag:{o.degree,o.complex,o.approximate,o.linear,o.expert,o.grid,o.ime}) w.put(flag);
    for(auto n:{o.digits,o.precision,o.historyLimit,o.drawingLimit}) w.put(n);
    w.value(s.ans);w.value(s.memory);
    w.put(count(s.bindings));
    for(auto& b:s.bindings) {
        w.put(b.name);w.put(count(b.params));
        for(auto& p:b.params) w.put(p);
        w.value(b.value);w.put(b.definition);
    }
    w.put(count(s.assumptions));
    for(auto& item:s.assumptions){w.put(item.name);w.put(item.flag);}
    w.draft(a.input);w.put(a.curveCount);w.put(a.curve);
    for(int i=0;i<a.curveCount;++i) w.draft(a.functions[i]);
    w.put(count(a.history));
    for(auto& h:a.history) {w.put(h.source);w.value(h.result);w.put(h.note);}
    w.put(count(a.drawings));
    for(auto& d:a.drawings) {
        w.put(count(d.functions));for(auto& f:d.functions) w.put(f);
        for(double n:{d.window.left,d.window.right,d.window.bottom,d.window.top}) w.put(decimal(n,17));
        w.put(d.degree);w.put(d.complex);
    }
    w.put(a.sheet.row);w.put(a.sheet.col);w.put(a.sheet.frequency);
    w.put(count(a.sheet.rows));
    for(auto& row:a.sheet.rows) for(auto& cell:row) w.put(cell);
    w.put(a.cellEditing);w.draft(a.cell);w.put(o.lowPower);
    return count(w.data)<=MaxSnapshot?std::move(w.data):Str();
}
bool loadApp(App& a,const Str& s) {
    if(!starts(s,"ArcLite/1/") || count(s)>MaxSnapshot || has(s,Str(1,'\0'))) return false;
    Reader r{s};App b;
    auto& o=b.cas.opts;
    o.degree=r.flag();o.complex=r.flag();o.approximate=r.flag();o.linear=r.flag();o.expert=r.flag();o.grid=r.flag();o.ime=r.flag();
    o.digits=r.read(50,3);o.precision=r.read(80,16);o.historyLimit=r.read(1000,1);o.drawingLimit=r.read(100,1);
    b.cas.state.ans=r.value(false);b.cas.state.memory=r.value();
    int numBindings=r.read(48),vars=0,functions=0;
    for(int i=0;i<numBindings;++i) {
        Binding entry;entry.name=r.get(32);
        if(!identifier(entry.name) || b.cas.state.find(entry.name)) return false;
        int n=r.read(4);
        if(n) ++functions;else ++vars;
        for(int j=0;j<n;j++) {
            Str parameter=r.get(32);
            if(!identifier(parameter)) return false;
            entry.params.push_back(parameter);
        }
        entry.value=r.value();
        entry.definition=r.get();
        if(!entry.definition.empty() && (!reusable(entry.definition) || entry.params.empty())) return false;
        if(entry.value.raw.empty()) return false;
        b.cas.state.bindings.push_back(std::move(entry));
    }
    if(vars>32 || functions>16) return false;
    int assumptions=r.read(32);
    Vec<Assumption> flags;
    for(int i=0;i<assumptions;++i) {
        Str name=r.get(32),flag=r.get(16);
        if(!identifier(name) || !oneOf(flag,"positive negative nonnegative nonzero integer real")) return false;
        flags.push_back({name,flag});
    }
    r.draft(b.input);b.curveCount=r.read(4,1);b.curve=r.read(b.curveCount-1);
    for(int i=0;i<b.curveCount;++i) r.draft(b.functions[i]);
    int history=r.read(o.historyLimit);
    for(int i=0;i<history && r.valid;++i)
        b.history.push_back({r.get(MaxInput),r.value(false),r.get(256)});
    int drawings=r.read(o.drawingLimit);
    for(int i=0;i<drawings && r.valid;++i) {
        Drawing d;int n=r.read(4,1);
        for(int k=0;k<n;++k) d.functions.push_back(r.get(MaxInput));
        for(double* value:{&d.window.left,&d.window.right,&d.window.bottom,&d.window.top})
            if(!real(r.get(40),*value)) return false;
        if(!d.window.valid()) return false;
        d.degree=r.flag();d.complex=r.flag();
        b.drawings.push_back(std::move(d));
    }
    Grid grid;grid.row=r.read(MaxRows-1);grid.col=r.read(2);grid.frequency=r.flag();
    int rows=r.read(MaxRows);
    for(int i=0;i<rows;++i) grid.rows.push_back({r.get(512),r.get(512),r.get(512)});
    if(!b.sheet.commit(std::move(grid),false)) return false;
    b.cellEditing=r.flag();r.draft(b.cell);
    if(r.pos<s.size()) o.lowPower=r.flag();
    if(!r.valid || r.pos!=s.size()) return false;
    b.plugins=a.plugins;b.host=a.host;b.cas.port=a.cas.port;b.cas.parse=a.cas.parse;b.cas.operations=a.cas.operations;
    auto oldFlags=a.cas.state.assumptions;
    a.cas.error.clear();a.cas.interrupted=false;
    for(auto& old:oldFlags) a.cas.ask("purge(arcv"+old.name+")",true);
    b.cas.ask("complex_mode("+number(o.complex)+")");
    for(auto& flag:flags) if(!b.cas.assume(flag.name,flag.flag)) break;
    if(!b.cas.error.empty()) {
        b.cas.reset();
        a.cas.error.clear();
        a.cas.ask("complex_mode("+number(a.cas.opts.complex)+")");
        for(auto& old:oldFlags) a.cas.assume(old.name,old.flag);
        return false;
    }
    for(auto& f:b.functions) f.linear=o.linear;
    b.trimHistory();
    a=std::move(b);
    return true;
}
} // namespace arc
