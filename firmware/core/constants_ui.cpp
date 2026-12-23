#include "app.hpp"

namespace arc {
namespace {
// The left and right columns are two focus states of one screen. Store the
// category in arg, the active item in choice and the right list origin in offset.
int divider(int width){return std::min(252,(width*37+50)/100);}
int firstConstant(int category) {
    for(int i=0;i<count(Constants);++i) if(Constants[i].group==category) return i;
    return 0;
}
int available(int category) {
    int start=firstConstant(category),n=0;
    while(start+n<count(Constants) && Constants[start+n].group==category) ++n;
    return n;
}
void selectGroup(Page& p,int index,bool enter) {
    if(index!=p.arg) {p.arg=index;p.choice=0;p.offset=0;}
    p.id=enter?"constants":"constantGroups";
}
void pick(App& app,int index) {
    auto& p=app.screen();
    if(index<0 || index>=available(p.arg)) {app.say("请选择列表中的编号",true);return;}
    auto& item=Constants[firstConstant(p.arg)+index];
    app.layer.clear();app.closeToField();
    if(auto* dest=app.destination()) {
        dest->insert("phys("+Str(item.key)+")");
        if(!dest->error.empty()) app.say(dest->error,true);
    }
}
void twoLines(Surface& g,const Str& text,Rect r,int size,Color fg,bool bold) {
    int font=bold?Bold:Regular;
    if(textWidth(text,size,font)<=r.w) {g.text(r.x,r.cy(),text,size,fg,font);return;}
    if(r.h<23){g.text(r.x,r.cy(),text,10,fg,font,r.w);return;}
    int i=0,end=0;
    while(i<count(text)) {
        rune(text,i);
        if(textWidth(text.substr(0,i),size,font)>r.w) break;
        end=i;
    }
    if(end==0)return;
    g.text(r.x,r.cy()-size/2,text.substr(0,end),size,fg,font);
    g.text(r.x,r.cy()+(size+1)/2,text.substr(end),size,fg,font,r.w);
}
void sign(Surface& g,const Constant& item,Rect box,Color color,int size) {
    Str symbol=item.symbol;
    int split=0;rune(symbol,split);
    if(Str(item.key)=="atm") split=count(symbol);
    auto first=symbol.substr(0,split),last=symbol.substr(split);
    int sub=std::max(9,size*7/10);
    int start=box.cx()-(textWidth(first,size,Italic)+textWidth(last,sub,Math))/2;
    g.text(start,box.cy()-(last.empty()?0:1),first,size,color,Italic);
    if(!last.empty()) g.text(start+textWidth(first,size,Italic),box.cy()+3,last,sub,color,Math);
}
}
bool paintConstants(App& a) {
    if(!oneOf(a.page(),"constantGroups constants")) return false;
    auto& p=a.screen();auto& g=a.g;
    int margin=std::max(0,(a.w-780)/2);
    int mid=margin+divider(a.w-2*margin),first=firstConstant(p.arg),n=available(p.arg);
    bool right=p.id=="constants";
    int size=a.w<295?11:12;
    a.drawHeader("科学常数");
    g.box({margin,a.top,mid-margin,a.body},ink::bar);
    g.line(mid,a.top,mid,a.bottom,ink::stroke);
    int wanted=a.expanded?33:27;
    int leftH=std::min(wanted+3,(a.body-4)/count(ConstantGroups));
    for(int i=0;i<count(ConstantGroups);++i) {
        bool current=p.arg==i,focus=current && !right;
        Rect r{margin+4,a.top+2+i*leftH,mid-margin-9,leftH-1};
        if(current) g.box(r,focus?ink::accent:ink::focus,6);
        g.center({r.x,r.y,16,r.h},shortcutLabel(i),11,focus?ink::white:ink::soft,Bold);
        Str name=ConstantGroups[i];
        int nameSize=size;
        if(textWidth(name,nameSize)>r.w-19 && textWidth(name,11)<=r.w-19) nameSize=11;
        if(r.h<23 && textWidth(name,nameSize)>r.w-19) name=i==2?"原子核":i==3?"物理化学":name;
        auto fg=focus?ink::white:current?ink::dark:ink::text;
        if(i==2 && textWidth(name,nameSize)>r.w-19 && r.h>=23) {
            g.text(r.x+17,r.cy()-6,"原子与",11,fg,current?Bold:Regular);
            g.text(r.x+17,r.cy()+6,"原子核常数",11,fg,current?Bold:Regular);
        } else twoLines(g,name,{r.x+17,r.y,r.w-19,r.h},nameSize,fg,current);
        g.hit(r,"category:"+number(i),ConstantGroups[i],focus?1:0);
    }
    int num=clamp((a.body-4)/wanted,1,n);
    int rh=std::min(wanted+2,(a.body-4)/num);
    p.offset=clamp(p.offset,0,n-num);
    if(p.choice<p.offset) p.offset=p.choice;
    if(p.choice>=p.offset+num) p.offset=p.choice-num+1;
    for(int i=p.offset;i<p.offset+num;++i) {
        bool current=p.choice==i,focus=right && current;
        auto& c=Constants[first+i];
        Rect r{mid+4,a.top+2+(i-p.offset)*rh,a.w-mid-margin-12,rh-1};
        if(current) g.box(r,focus?ink::accent:ink::tint,6);
        g.center({r.x,r.y,16,r.h},shortcutLabel(i),11,focus?ink::white:ink::dim,Bold);
        int symbolWidth=a.w<295?29:34;
        sign(g,c,{r.x+16,r.y,symbolWidth,r.h},focus?ink::white:ink::green,size+3);
        int x=r.x+symbolWidth+18,rightEdge=r.right()-3;
        if(a.w>=470) {
            auto unit=fitText(c.unit,r.w/3,11,Math);
            g.endText(r.right()-6,r.cy(),unit,11,focus?ink::white:ink::dim,Math);
            rightEdge-=textWidth(unit,11,Math)+12;
        }
        twoLines(g,c.label,{x,r.y,rightEdge-x,r.h},size,focus?ink::white:ink::text,current);
        g.hit(r,"constant:"+number(i),c.label,focus?1:0);
    }
    if(n>num) {
        int size=std::max(9,(a.body-4)*num/n);
        g.box({a.w-margin-5,a.top+2,2,a.body-4},ink::stroke,1);
        g.box({a.w-margin-6,a.top+2+(a.body-4-size)*p.offset/(n-num),3,size},ink::soft,1);
    }
    a.keys({soft("选择","exec",true),soft("返回","exit")});
    a.caption=right?Str("SI · ")+Constants[first+p.choice].unit:"CODATA 2022 · SI";
    return true;
}
bool constantsKey(App& a,const Str& key) {
    if(!oneOf(a.page(),"constantGroups constants")) return false;
    auto& p=a.screen();
    bool right=p.id=="constants";
    int n=available(p.arg);
    if(key=="left") a.back();
    else if(key=="exec" || key=="right") {
        if(right) pick(a,p.choice);
        else selectGroup(p,p.arg,true);
    } else if(starts(key,"category:")) {
        int i=natural(key.substr(9),count(ConstantGroups)-1);
        if(i>=0) selectGroup(p,i,true);
    } else if(starts(key,"constant:")) pick(a,natural(key.substr(9),n-1));
    else if(oneOf(key,"up down prev next home end")) {
        auto index=[&](int i,int count){return key=="home"?0:key=="end"?count-1:wrap(i+dir(key),count);};
        if(right) p.choice=index(p.choice,n);
        else selectGroup(p,index(p.arg,count(ConstantGroups)),false);
    } else if(starts(key,"txt:")) {
        int i=shortcut(key);
        if(i<0 || i>=(right?n:count(ConstantGroups))) a.say("请选择列表中的编号",true);
        else if(right) pick(a,i);
        else selectGroup(p,i,true);
    }
    return true;
}
} // namespace arc
