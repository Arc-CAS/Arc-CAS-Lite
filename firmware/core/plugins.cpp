#include "app.hpp"

namespace arc {
bool Registry::hasPlugin(const Str& id)const {
    for(auto& p:plugins) if(id==p.id) return true;
    return false;
}
const Route* Registry::find(const Str& id)const {
    for(auto& r:routes) if(r.id==id) return &r;
    return nullptr;
}
bool Registry::addOperation(Operation op) {
    if(!op.translate || !identifier(op.name) || functionName(op.name) || operations.size()>=32 ||
       op.minArgs<1 || op.minArgs>op.maxArgs || op.maxArgs>32) return false;
    for(auto& existing:operations) if(existing.name==op.name) return false;
    operations.push_back(std::move(op));return true;
}
bool Registry::add(Route route) {
    if(!route.handle || !route.paint || route.id.empty() || find(route.id) || routes.size()>=36) return false;
    auto pos=std::find_if(routes.begin(),routes.end(),[](auto& r){return r.id=="settings";});
    routes.insert(pos,std::move(route));return true;
}
bool Registry::use(const Plugin& p) {
    error.clear();
    if(!p.id || !*p.id || !p.install || p.api!=Protocol || hasPlugin(p.id) || plugins.size()>=48) {
        error="插件名称、协议或容量无效";return false;
    }
    if(p.needs && *p.needs) for(auto& dep:split(p.needs,' ')) if(!hasPlugin(dep)) {
        error="缺少插件 "+dep;return false;
    }
    Registry trial=*this;
    if(!p.install(trial)) {error=Str("无法装配 ")+p.id;return false;}
    trial.plugins.push_back(p);
    *this=std::move(trial);
    return true;
}
namespace {
bool ok(Registry&){return true;}
bool settings(Registry& r){return r.add({"settings","设置","输入、精度、角度与显示",paintSettings,settingsKey});}
bool syntax(Registry& r){r.parse=[](Syntax& t,const Str& s){return t.parse(s);};return true;}
bool giac(Registry& r) {
    r.calculate=[](Engine& c,const Str& s,bool commit){return c.run(s,commit);};
    return r.driver.evaluate!=nullptr;
}
bool editor(Registry& r) {
    r.edit=editKey;r.serialize=writeMath;
    r.formula=[](Surface& g,Rect rect,const Editor& e,int size,const Str& hint){g.formula(rect,e,size,hint);};
    return true;
}
bool workspace(Registry& r){return r.add({"cas","CAS 计算","精确计算、化简、解方程与微积分",paintCas,casKey});}
bool graph(Registry& r) {
    r.plot=[](Graph& g,Engine& c,const Strings& s,int n){return g.draw(c,s,n);};
    r.analyze=[](Graph& g,Engine& c,Analysis m,int a,int b){return g.analyze(c,m,a,b);};
    return r.add({"graph","图形","画函数、追踪坐标、寻找交点",paintGraph,graphKey});
}
bool statistics(Registry& r) {
    r.statistics=[](Sheet& s,Engine& c,int i){return s.analyze(c,i);};
    return r.add({"statistics","统计","在表格里分析数据与拟合曲线",paintStats,statsKey});
}
bool storage(Registry& r){r.save=saveApp;r.restore=loadApp;return true;}
const Plugin builtin[]={
    {"platform",1,"",ok},
    {"syntax",1,"",syntax},
    {"giac",1,"syntax platform",giac},
    {"notation",1,"syntax",editor},
    {"catalog",1,"giac notation",ok,toolsKey,paintTools},
    {"scientific-constants",1,"catalog",ok,constantsKey,paintConstants},
    {"cas",1,"catalog",workspace},
    {"history",1,"cas",ok,historyKey,paintHistory},
    {"graph",1,"history",graph,plotKey,paintPlot},
    {"settings",1,"cas",settings,settingChildKey,paintSettingChild},
    {"storage",1,"history settings",storage},
    {"stat-table",1,"graph",statistics,reportKey,paintReport}
};
}
bool registerBuiltins(Registry& r,Driver driver,bool withStats) {
    r.driver=driver;
    for(auto& plugin:builtin) if(withStats || Str(plugin.id)!="stat-table") {
        if(!r.use(plugin)) return false;
    }
    return true;
}
} // namespace arc
