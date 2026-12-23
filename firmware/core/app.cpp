#include "app.hpp"

namespace arc {
namespace {
constexpr char Shortcuts[]="1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ";
bool editPage(const Str& p) {return oneOf(p,"cas graph statistics guide window");}
}
int shortcut(const Str& key) {
    if(key.size()==2 && key[0]=='f' && key[1]>='1' && key[1]<='6') return key[1]-'1';
    if(key.size()!=5 || !starts(key,"txt:")) return -1;
    char c=key[4];
    if(c>='a' && c<='z') c=char(c-'a'+'A');
    auto p=std::strchr(Shortcuts,c);
    return p?int(p-Shortcuts):-1;
}
Str shortcutLabel(int i){return i>=0 && i<36?Str(1,Shortcuts[i]):"";}
bool App::init(Driver d,bool container,bool withStats) {
    host=container;
    if(!registerBuiltins(plugins,d,withStats)) return false;
    cas.port=plugins.driver;cas.parse=plugins.parse;cas.operations=plugins.operations;
    return true;
}
bool App::install(const Plugin& plugin) {
    if(!plugins.use(plugin)) return false;
    cas.port=plugins.driver;
    cas.parse=plugins.parse;
    cas.operations=plugins.operations;
    return true;
}
void App::open(const Str& id,int choice,int arg,const Str& data) {
    if(stack.size()>=12) {say("请先返回上一级",true);return;}
    stack.push_back({id,choice,arg,0,data});
}
void App::go(const Str& name) {
    if(name!="home" && !plugins.find(name)) {say("当前未安装该页面",true);return;}
    stack.clear();route=name;historyCursor=-1;historyScroll=0;tape={};preview=-1;layer.clear();
    tracing=false;marker=-1;
    if(route!="home") for(int i=0;i<count(plugins.routes);++i)
        if(plugins.routes[i].id==route) home=i;
    if(name=="statistics") sheet.recalc(cas);
}
void App::back() {
    if(page()=="constants") {screen().id="constantGroups";return;}
    if(!stack.empty()) {stack.pop_back();return;}
    if(route=="statistics" && cellEditing) {cellEditing=false;return;}
    if(route=="cas" && (historyCursor>=0 || tape.start>=0)) {historyCursor=-1;historyScroll=0;tape={};return;}
    go("home");
}
void App::closeToField() {
    while(!stack.empty() && !editPage(page())) stack.pop_back();
}
Editor* App::destination() {
    for(auto it=stack.rbegin();it!=stack.rend();++it) {
        if(it->id=="guide" && guide.index<count(guide.fields)) return &guide.fields[guide.index];
        if(it->id=="window") return &limits[bound];
    }
    if(route=="cas") return &input;
    if(route=="graph") return &functions[curve];
    if(route=="statistics" && cellEditing) return &cell;
    return nullptr;
}
Editor* App::field() {return (editPage(page()) || page()=="keyboard") && historyCursor<0?destination():nullptr;}
void App::toggleMode(){cas.opts.approximate=!cas.opts.approximate;preview=-1;}
void App::toggleAngle() {
    cas.opts.degree=!cas.opts.degree;
    if(route=="graph" && !stack.empty() && stack.front().id=="plot") {
        stack.resize(1);drawGraph();
        if(warning) cas.opts.degree=!cas.opts.degree;
    }
    if(route=="statistics") {sheet.recalc(cas);if(page()=="report" || page()=="chart") stack.clear();}
}
void App::reset() {
    auto settings=cas.opts;
    auto modules=std::move(plugins);
    bool hosted=host;
    cas.reset();
    *this=App{};
    plugins=std::move(modules);host=hosted;
    cas.opts=settings;cas.port=plugins.driver;cas.parse=plugins.parse;cas.operations=plugins.operations;
    input.linear=cell.linear=settings.linear;
    for(auto& e:functions) e.linear=settings.linear;
    say("已清空记录与变量，设置保留");
}
void App::clip(const Str& content) {
    if(content.empty()) {say("没有可复制的内容",true);return;}
    clipboard=content;hostRequest="copy";say("已复制");
}
void App::keys(std::initializer_list<SoftKey> entries) {
    int index=0;
    for(auto& entry:entries) {if(index==6) break; soft[index++]=entry;}
}
int App::inputHeight(const Editor& e,int limit)const {
    int minimum=h<175?30:expanded?39:34;
    return clamp(editorHeight(e,inputSize())+12,minimum,std::max(minimum,limit));
}
void App::fieldBox(Rect r,const Editor& e,const Str& hint,const Str& action) {
    bool browsing=page()=="cas" && historyCursor>=0;
    int radius=clamp(r.h/4,7,10);
    g.box(r,browsing?ink::nav:ink::outline,radius);
    if(!browsing) g.box(r.inset(1),ink::field,radius-1);
    int extra=0;
    if(!action.empty()) {
        int sz=std::min(expanded?40:34,r.h);
        Rect b{r.right()-sz-2,r.cy()-sz/2,sz,sz};
        g.icon("enter",b.cx()-9,b.cy()-9,18,browsing?ink::soft:ink::accent);
        g.hit(b,browsing?"resume":action,browsing?"返回输入":"确认输入");extra=sz;
    }
    Rect area=r.inset(4);area.w-=extra;
    if(browsing) {
        g.text(area.x+8,area.cy(),hint,12,ink::soft,Regular,area.w-12);
        g.hit(area,"resume","返回输入");
    } else plugins.formula(g,area,e,inputSize(),hint);
}
void App::drawHeader(const Str& title) {
    int mid=top/2;
    g.box({0,0,w,top},ink::bar);g.line(0,top-1,w,top-1,ink::stroke);
    bool main=page()=="home";
    g.icon(main?"brand":stack.empty()?"menu":"back",gutter(),mid-8,16,main?ink::accent:ink::dim);
    if(!main) g.hit({0,0,gutter()+24,top},stack.empty()?"menu":"exit",stack.empty()?"主菜单":"返回");
    int x=w-gutter()+3;
    auto icon=[&](const Str& name,const Str& key,const Str& label) {
        x-=26;g.icon(name,x+5,mid-8,16,ink::dim);
        g.hit({x,0,26,top},key,label);
    };
    if(host) icon(expanded?"collapse":"expand","layout",expanded?"恢复计算器面板":"切换大屏 APP");
    if(page()=="graph") icon("history","drawings","绘图记录");
    else if(field() && (w>=300 || panel==Panel::Screen)) icon("keyboard","compact","屏内键盘");
    int pill=std::min(19,top-5);
    auto chip=[&](const Str& name,const Str& key,const Str& label,Color bg,Color color) {
        x-=37;
        Rect b{x,mid-pill/2,34,pill};
        g.box(b,bg,9);g.center(b,name,11,color,Bold);g.hit({x-1,0,37,top},key,label);
    };
    chip(cas.opts.degree?"DEG":"RAD","angle","角度单位",ink::tint,ink::dark);
    const char* mode=cas.opts.approximate?"近似":"精确";
    chip(mode,"toggle",mode,0xe2e7f2,ink::slate);
    if(!layer.empty() || cas.opts.complex) {
        Str badge=layer.empty()?"ℂ":layer=="shift"?"SHIFT":layer=="alphalock"?"ALPHA·":"ALPHA";
        if(w<300 && !layer.empty()) badge=layer=="shift"?"S":"A";
        x-=textWidth(badge,10,Bold)+6;
        g.text(x,mid,badge,10,ink::green,Bold);
    }
    int start=gutter()+24;
    g.text(start,mid,title,13,ink::text,Bold,std::max(20,x-start-3));
}
void App::renderBar() {
    int height=h-bottom,mid=bottom+height/2;
    g.box({0,bottom,w,height},ink::nav);g.line(0,bottom,w,bottom,ink::stroke);
    int margin=std::max(clamp(w/72,3,10),(w-1040)/2),gap=w<300?2:4;
    int usable=w-margin*2+gap;
    if(page()=="home" && count(plugins.routes)<=4) {
        int x=margin+4;
        for(auto& text:{"‹","›","选择","EXE","打开"}) {
            bool key=Str(text)!="选择" && Str(text)!="打开";
            int span=textWidth(text,11,Regular)+(key?8:4);
            Rect r{x,mid-8,span,16};
            if(key) g.box(r,0xe1e5f4,4);
            g.center(r,text,11,ink::dim,key?Bold:Regular);
            if(key) g.hit({x,bottom,span,height},Str(text)=="EXE"?"exec":Str(text)=="‹"?"left":"right",text);
            x+=span+(key?2:8);
        }
        if(host) {
            g.endText(w-margin-56,mid,"小窗",12,ink::dim,Bold);
            g.hit({w-margin-88,bottom,40,height},"smallWindow","小窗");
        }
        g.endText(w-margin-5,mid,"帮助",12,ink::dark,Bold);
        g.hit({w-margin-44,bottom,44,height},"help","帮助");
        return;
    }
    for(int k=0;k<6;++k) {
        auto& key=soft[k];
        if(key.label.empty()) continue;
        Rect target{margin+k*usable/6,bottom,(k+1)*usable/6-k*usable/6-gap,height};
        int gapY=expanded && h>=260?4:3;
        Rect r{target.x,bottom+gapY,target.w,height-2*gapY};
        Color fg=key.strong?ink::white:ink::slate;
        int size=w<300?11:expanded || w>=355?13:12;
        while(size>10 && textWidth(key.label,size,Bold)>r.w-2) --size;
        g.box(r,key.strong?ink::accent:ink::white,clamp(r.h/4,5,8));
        g.center(r,key.label,size,fg,Bold);
        target.x-=gap/2;target.w+=gap;
        g.hit(target,key.command,key.label);
    }
    if(!caption.empty()) {
        int room=w-margin-usable/3-14;
        g.endText(w-margin-4,mid,fitText(caption,room,12),12,ink::dark);
    }
}
void App::paint(int width,int height) {
    g.begin(width,height);g.fractional=host;
    w=g.width;h=g.height;
    top=h<175?24:expanded && h>=260?34:28;
    // A 320-wide screen has 26 px keys and a 32 px hit band. Touch layouts
    // get wider finger targets without scaling the mathematical content.
    int button=clamp((w*79+500)/1000,26,34);
    if(expanded) button=clamp(button,32,38);
    if(h<260) button=std::min(button,expanded?29:27);
    if(h<175) button=26;
    bottom=h-button-(expanded && h>=260?8:6);
    body=bottom-top;
    soft={};items.clear();caption.clear();
    bool painted=false;
    if(stack.empty()) {
        if(route=="home") paintHome(*this);
        else if(auto* r=plugins.find(route)) r->paint(*this);
        painted=true;
    } else for(auto i=plugins.plugins.rbegin();i!=plugins.plugins.rend();++i)
        if(i->view && i->view(*this)) {painted=true;break;}
    if(!painted) {drawHeader("未注册页面");keys({arc::soft("返回","exit")});}
    if(menuSize()>0) renderItems();
    renderBar();
    if(!notice.empty()) {
        int span=std::min(w-16,textWidth(notice,13)+24);
        Rect r{(w-span)/2,field()?top+2:bottom-32,span,29};
        g.box(r,warning?ink::red:ink::text,9);
        g.center(r,notice,13,ink::white);g.hit(r,"dismiss","关闭提示");
    }
}
void App::menu(const Str& title,Menu list) {
    drawHeader(title);items=std::move(list);
    keys({arc::soft("选择","choose",true),arc::soft("返回","exit")});
}
void App::renderItems() {
    int n=menuSize();
    bool records=page()=="history";
    int& active=stack.empty()?settingsIndex:screen().choice;
    active=clamp(active,0,n-1);
    bool settings=page()=="settings",report=page()=="report",choosing=page()=="choices";
    int heading=report && statTask>=3?23:choosing && body>=122?27:0;
    int space=body-heading;
    bool hasHints=records || std::any_of(items.begin(),items.end(),[](auto& item){return !item.hint.empty();});
    bool side=w>=500 && hasHints;
    bool compact=settings || !hasHints || side;
    int wanted=compact?(expanded?40:32):(expanded?44:37);
    int rows=std::min(n,std::max(1,(space-4)/wanted));
    int rowH=std::min(wanted+2,(space-4)/rows);
    int& offset=stack.empty()?settingsOffset:screen().offset;
    offset=clamp(offset,0,n-rows);
    if(active<offset) offset=active;
    if(active>=offset+rows) offset=active-rows+1;
    int inset=insetFor(settings || choosing?680:780);
    for(int i=offset;i<offset+rows;++i) {
        Item row;
        if(records) {
            auto& item=history[n-1-i];
            bool approx=cas.opts.approximate;
            row={mathSummary(item.source),(item.result.about(approx)?"≈ ":"= ")+mathSummary(displayValue(item.result,approx)),"openRecord:"+number(n-1-i)};
        }
        const auto& entry=records?row:items[i];bool current=i==active;
        Rect r{inset,top+heading+2+(i-offset)*rowH,w-inset*2,rowH-1};
        if(current) g.box(r,ink::tint,7);
        int x=r.x+8;
        int right=r.right()-22;
        int titleSize=expanded?15:14;
        int hintSize=expanded?12:11;
        bool value=!entry.value.empty() && !choosing;
        if(value) {
            int valueSize=12;
            int span=report?r.w-38-textWidth(entry.label,titleSize,Bold):r.w*45/100;
            Str shown=fitText(entry.value,std::max(40,span),valueSize,Bold);
            g.endText(right,r.cy(),shown,valueSize,report?ink::dark:ink::accent,Bold);
            right-=textWidth(shown,valueSize,Bold)+9;
        }
        bool hint=!entry.hint.empty() && !settings;
        int nameWidth=hint && side?r.w*45/100:right-x;
        Color label=entry.command=="reset"?ink::red:ink::text;
        g.text(x,r.cy()-(hint && !side?8:0),entry.label,titleSize,label,Bold,nameWidth);
        if(hint) {
            int hx=side?x+r.w*47/100:x;
            g.text(hx,r.cy()+(side?0:9),entry.hint,hintSize,ink::hint,Regular,std::max(12,right-hx));
        }
        if(choosing) {
            if(!entry.value.empty()) g.icon("check",r.right()-25,r.cy()-8,17,ink::accent);
        } else if(settings || current) g.icon("more",r.right()-17,r.cy()-6,12,current?ink::accent:ink::soft);
        int state=static_cast<int>(current)+(choosing && !entry.value.empty()?2:0);
        g.hit(r,"pick:"+number(i),entry.label+(value?(report?"   ":"  ")+entry.value:""),state);
    }
    if(n>rows) g.box({w-inset+2,top+heading+space*offset/n,3,std::max(8,space*rows/n)},ink::soft,2);
}
bool App::listKey(const Str& key) {
    int n=menuSize();
    if(!n) return false;
    int& choice=stack.empty()?settingsIndex:screen().choice;
    if(key=="up" || key=="down" || key=="prev" || key=="next") {choice=wrap(choice+dir(key),n);return true;}
    if(key=="home" || key=="end") {choice=key=="home"?0:n-1;return true;}
    int direct=-1;
    if(starts(key,"pick:")) direct=natural(key.substr(5),n-1);
    else if(starts(key,"txt:")) direct=shortcut(key);
    if(direct>=0 && direct<n) choice=direct;
    else if(!oneOf(key,"choose exec right")) return false;
    auto action=page()=="history"?"openRecord:"+number(n-1-choice):items[choice].command;
    if(action.empty()) return false;
    return execute(action);
}
void App::tap(int x,int y,int kind) {
    Str key=g.target(x,y);
    if((kind==4 || key=="tapeRail") && page()=="cas" && !history.empty()) {
        int span=std::max(1,tape.last-tape.first+1);
        int position=(y-tape.area.y)*count(history)/std::max(1,tape.area.h);
        scrollHistory(position-span/2-tape.first);
        return;
    }
    if(key=="caret" && field()) {
        auto* e=field();
        if(kind==4) return;
        auto c=g.nearest(x,y,kind==1?&e->path:nullptr);
        e->locate(c,kind==1);
        if(kind==2) e->select();
        if(kind==0 && cas.opts.ime) hostRequest="ime";
        notice.clear();
    } else if(key=="point" && g.plotBox.w>0 && !graph.curves.empty()) {
        marker=-1;tracing=true;
        int n=count(graph.curves[curve].y)-1;
        trace(clamp((x-g.plotBox.x)*n/std::max(g.plotBox.w-1,1),0,n));
    } else if(kind==0 && !key.empty()) press(key);
    else if(kind==3 && starts(key,"tplpick:") && page()=="templates")
        screen().choice=natural(key.substr(8),27,0);
}
void App::drag(int dx,int dy,int fromX,int fromY) {
    if(page()=="plot" && g.plotBox.w && g.plotBox.h) {
        Window next=graph.range;next.change(1,-double(dx)/g.plotBox.w,double(dy)/g.plotBox.h);
        replot(next);
    } else if(page()=="cas") {
        Str initial=g.target(fromX,fromY);
        if(initial=="tapeRail") {
            int span=std::max(1,tape.last-tape.first+1);
            int total=std::max(0,count(history)-span);
            int track=tape.area.h-std::max(9,tape.area.h*span/std::max(1,count(history)));
            int amount=dy*total/std::max(1,track);
            scrollHistory(amount?amount:dy>0?1:-1);
        } else if(std::abs(dx)>std::abs(dy)) {
            bool output=starts(initial,"detail:");
            int row=output||starts(initial,"reuse:")?natural(initial.substr(initial.find(':')+1),count(history)-1):-1;
            panHistory(row<0?tape.latestLong:2*row+int(output),-dx);
        } else if(std::abs(dy)>5) scrollHistory((dy>0?-1:1)*std::max(1,std::abs(dy)/44));
    } else if(page()=="detail" && std::abs(dx)>std::abs(dy)) historyScroll=clamp(historyScroll-dx,0,100000);
    else if(page()=="detail" && dy) screen().offset=clamp(screen().offset-dy,0,100000);
    else if(std::abs(dy)>5) {
        if(oneOf(page(),"constantGroups constants") && fromX>=0) {
            Str hit=g.target(fromX,fromY);
            if(starts(hit,"category:")) screen().id="constantGroups";
            if(starts(hit,"constant:")) screen().id="constants";
        }
        int steps=clamp(std::abs(dy)/30,1,20);
        for(int i=0;i<steps;++i) press(dy>0?"up":"down");
    }
}
void App::press(Str key,bool system,bool shifted) {
    notice.clear();warning=false;hostRequest.clear();
    if(key=="dismiss") return;
    if(key=="resume") {historyCursor=-1;historyScroll=0;tape={};return;}
    if(key=="shift") {layer=layer=="shift"?"":"shift";return;}
    if(key=="alpha") {layer=layer=="alpha"?"alphalock":layer=="alphalock"?"":"alpha";return;}
    shift=shifted || layer=="shift";physical=system;
    if(layer!="alphalock") layer.clear();
    if(key=="menu") {go("home");return;}
    if(key=="settings") {go("settings");return;}
    if(key=="layout") {if(host) hostRequest="layout";return;}
    if(key=="toggle") {toggleMode();return;}
    if(key=="angle") {toggleAngle();return;}
    if(key=="reset") {open("confirm",0,0,"reset");return;}
    if(key=="exit") {
        if(page()=="plot" && (tracing || marker!=-1)) {tracing=false;marker=-1;return;}
        if(page()=="guide" && guide.index>0) {--guide.index;return;}
        if(!layer.empty()) layer.clear();
        back();return;
    }
    if(key.size()==2 && key[0]=='f' && key[1]>='1' && key[1]<='6') {
        auto command=soft[key[1]-'1'].command;
        if(command.empty()) return;
        press(command,system,shift);return;
    }
    if(route=="settings" && stack.empty() && settingsKey(*this,key)) return;
    if(key=="left" && menuSize()>0) {back();return;}
    if(listKey(key)) return;
    if(!stack.empty()) {
        for(auto i=plugins.plugins.rbegin();i!=plugins.plugins.rend();++i)
            if(i->key && i->key(*this,key)) return;
    } else if(route=="home") {homeKey(*this,key);return;}
    else if(auto* r=plugins.find(route);r && r->handle(*this,key)) return;
    if(execute(key)) return;
    if(auto* e=field()) {
        e->error.clear();
        plugins.edit(*this,*e,key);
        if(!e->error.empty()) say(e->error,true);
    }
}
} // namespace arc
