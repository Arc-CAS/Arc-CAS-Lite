#include "app.hpp"

namespace arc {
namespace {
enum Setting { Input,Mode,Angle,Domain,Display,Digits,Precision,Layout,Power,Ime };
constexpr const char* names[]={
    "输入方式","操作模式","角度单位","计算数域","结果显示","显示有效位数","数值求解精度",
    "面板布局","低功耗模式","系统自带键盘"
};
constexpr const char* layouts[]={"auto","joined","split","screen","app"};
constexpr const char* descriptions[]={
    "选择公式的编辑与排版方式","选择运算后怎样填写参数","影响圆三角函数和绘图",
    "复数域允许虚数与复数解","保留精确值，切换默认显示","新结果的小数显示位数",
    "数值求根和近似计算的目标位数","切换外部面板，保留当前输入","降低绘图采样与容器像素开销",
    "点输入框时允许调出系统键盘"
};
constexpr int decimalPlaces[]={6,8,10,12,16,24,32,50};
constexpr int solvePlaces[]={16,24,32,50,80};
struct Choice {int value;Str label;};
Vec<Choice> optionsFor(int index,const Options& options) {
    switch(index) {
    case Input:return {{0,"自然书写"},{1,"单行输入"}};
    case Mode:return {{0,"引导"},{1,"专业"}};
    case Angle:return {{0,"弧度 RAD"},{1,"角度 DEG"}};
    case Domain:return {{0,"实数"},{1,"复数"}};
    case Display:return {{0,"精确"},{1,"近似"}};
    case Digits:case Precision:{
        Vec<Choice> values;
        int previous=index==Digits?options.digits:options.precision;
        auto add=[&](int n){values.push_back({n,number(n)+" 位"});};
        if(index==Digits) for(int n:decimalPlaces) add(n);
        else for(int n:solvePlaces) add(n);
        // Existing v0.0.7 sessions may contain values between presets.
        if(std::none_of(values.begin(),values.end(),[&](auto& it){return it.value==previous;})) {
            add(previous);
            std::sort(values.begin(),values.end(),[](auto& a,auto& b){return a.value<b.value;});
        }
        return values;
    }
    case Layout:return {{0,"自动布局"},{1,"一体面板"},{2,"分离面板"},{3,"仅屏幕"},{4,"大屏 APP"}};
    case Power:return {{0,"关"},{1,"开"}};
    case Ime:return {{1,"允许"},{0,"关闭"}};
    default:return {};
    }
}
int activeOption(const App& a,int index) {
    auto& o=a.cas.opts;
    int values[]={o.linear,o.expert,o.degree,o.complex,o.approximate,o.digits,o.precision,
                  int(a.panel),o.lowPower,o.ime};
    return values[index];
}
int selectedIndex(const App& a,int index,const Vec<Choice>& values) {
    int selected=activeOption(a,index);
    for(int i=0;i<count(values);++i) if(values[i].value==selected) return i;
    return 0;
}
void capacity(App& a) {
    auto& g=a.g;auto& p=a.screen();
    a.drawHeader("数据存储容量");
    int left=a.insetFor(470),w=a.w-2*left;
    int height=std::min(a.expanded?54:45,(a.body-5)/2);
    int top=a.top+(a.body-height*2)/2;
    for(int i=0;i<2;++i) {
        Str label=i?"绘图记录":"计算历史";
        Rect r{left,top+i*height,w,height-4};
        bool active=p.choice==i;
        g.box(r,active?ink::tint:ink::nav,9);
        g.text(r.x+9,r.cy(),label,13,ink::text,active?Bold:Regular);
        int size=std::min(36,r.h-4),numberW=std::min(74,w-76-2*size);
        int x=r.right()-size-numberW-7;
        g.button({x-size,r.cy()-size/2,size,size},"−","less:"+number(i),ink::white,ink::accent,18);
        Rect amount{x,r.y,numberW,r.h};
        g.center(amount,number(a.capacityValues[i]),16,active?ink::dark:ink::text,Math);
        g.hit(amount,"capacityField:"+number(i),label+"上限");
        g.button({x+numberW,r.cy()-size/2,size,size},"+","more:"+number(i),ink::white,ink::accent,18);
    }
    a.caption=p.choice?"每次 1 组":"每次 10 条";
    a.keys({soft("保存","exec",true),soft("取消","exit")});
}
}
void App::showSettings() {
    auto& o=cas.opts;
    Menu m;
    for(int i=0;i<count(names);++i) {
        if(!host && (i==Layout || i==Ime)) continue;
        auto choices=optionsFor(i,o);
        m.push_back({names[i],{},"option:"+number(i),choices[selectedIndex(*this,i,choices)].label});
    }
    m.push_back({"数据存储容量",{},"capacity",number(o.historyLimit)+" 条 / "+number(o.drawingLimit)+" 组"});
    m.push_back({"绘图记录",{},"drawings",number(count(drawings))+" 组"});
    m.push_back({"使用帮助",{},"help","v"+Str(Version)});
    m.push_back({"清空本机记录",{},"reset"});
    menu("设置",std::move(m));
    keys({arc::soft("更改","choose",true),arc::soft("返回","exit"),arc::soft("帮助","help"),
          {},{},host?arc::soft("键盘","ime"):SoftKey{}});
}
void App::openSetting(int index) {
    if(index<0 || index>=count(names) || (!host && (index==Layout || index==Ime))) return;
    auto values=optionsFor(index,cas.opts);
    open("choices",selectedIndex(*this,index,values),index);
}
void App::chooseSetting(int i) {
    if(page()!="choices") return;
    auto& o=cas.opts;
    int index=screen().arg;
    auto values=optionsFor(index,o);
    if(i<0 || i>=count(values)) return;
    int next=values[i].value;
    if(next==activeOption(*this,index)) {back();return;}
    switch(index) {
    case Input:{
        bool holes=has(input.source(),"□") || (cellEditing && has(cell.source(),"□"));
        for(int j=0;j<curveCount;++j) holes|=has(functions[j].source(),"□");
        if(holes) {say("请先填好模板中的空框",true);return;}
        o.linear=next;
        input.switchMode(o.linear);
        if(cellEditing) cell.switchMode(o.linear);
        for(int j=0;j<curveCount;++j) functions[j].switchMode(o.linear);
        for(int j=curveCount;j<4;++j) functions[j].linear=o.linear;
        break;
    }
    case Mode:o.expert=next;break;
    case Angle:o.degree=next;break;
    case Domain:{
        cas.error.clear();cas.interrupted=false;
        Str result=cas.ask("complex_mode("+number(next)+")");
        if(result.empty()) {say("无法切换数域",true);return;}
        o.complex=next;break;
    }
    case Display:o.approximate=next;preview=-1;break;
    case Digits:o.digits=next;break;
    case Precision:o.precision=next;break;
    case Layout:hostRequest="layout:"+Str(layouts[next]);break;
    case Power:o.lowPower=next;break;
    case Ime:o.ime=next;break;
    }
    back();
}
void App::applyCapacity(bool confirmed) {
    int lostHistory=std::max(0,count(history)-capacityValues[0]);
    int lostPlots=std::max(0,count(drawings)-capacityValues[1]);
    if(!confirmed && (lostHistory || lostPlots)) {
        open("confirm",0,0,"capacity");
        return;
    }
    cas.opts.historyLimit=capacityValues[0];
    cas.opts.drawingLimit=capacityValues[1];
    trimHistory();tape={};back();say("已保存数据存储容量");
}
void paintSettings(App& app) {app.showSettings();}
bool settingsKey(App& a,const Str& key) {
    if(key=="ime" && a.host) {a.openSetting(Ime);return true;}
    if(key=="left" || key=="right") {
        a.settingsIndex=wrap(a.settingsIndex+dir(key),count(a.items));return true;
    }
    return false;
}
bool paintSettingChild(App& a) {
    if(a.page()=="capacity") {capacity(a);return true;}
    if(a.page()!="choices") return false;
    auto& p=a.screen();
    auto values=optionsFor(p.arg,a.cas.opts);
    int selected=selectedIndex(a,p.arg,values);
    Menu m;
    for(int j=0;j<count(values);++j)
        m.push_back({values[j].label,{},"set:"+number(j),selected==j?"selected":""});
    a.menu(names[p.arg],std::move(m));
    if(a.body>=122) {
        int pad=a.insetFor(680);
        a.g.text(pad+8,a.top+14,descriptions[p.arg],12,ink::dim,Regular,a.w-2*pad-12);
    }
    a.keys({soft("确定","choose",true),soft("取消","exit")});
    return true;
}
bool settingChildKey(App& a,const Str& key) {
    if(a.page()!="capacity") return false;
    auto& p=a.screen();
    if(key=="exec") {a.applyCapacity();return true;}
    if(key=="up" || key=="down" || key=="prev" || key=="next") {
        p.choice=1-p.choice;p.data.clear();return true;
    }
    if(starts(key,"capacityField:") || starts(key,"less:") || starts(key,"more:")) {
        p.choice=key.back()=='1';p.data.clear();
    }
    int& value=a.capacityValues[p.choice];
    int max=p.choice?100:1000,step=p.choice?1:10;
    if(oneOf(key,"left txt:- right txt:+") || starts(key,"less:") || starts(key,"more:")) {
        int sign=key=="left" || key=="txt:-" || starts(key,"less:")?-1:1;
        p.data.clear();value=clamp(value+step*sign,1,max);
    } else if((key.size()==5 && starts(key,"txt:") && digit(key[4])) || key=="delete" || key=="clear") {
        if(key=="delete") {
            if(p.data.empty()) p.data=number(value);
            p.data.pop_back();
        } else if(key=="clear") p.data.clear();
        else p.data+=key[4];
        if(p.data.empty()) value=p.choice?10:100;
        else {
            int typed=natural(p.data,max);
            if(typed<1) {p.data.clear();a.say("请输入 1–"+number(max),true);}
            else value=typed;
        }
    }
    return true;
}
} // namespace arc
