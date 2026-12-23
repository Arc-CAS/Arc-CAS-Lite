#include "app.hpp"

namespace arc {
void paintHome(App& a) {
    auto& g=a.g;
    a.drawHeader("弧光 CAS Lite");
    int n=count(a.plugins.routes),cols=std::min(n,4),rows=(n+cols-1)/cols;
    int gap=a.w>=480?10:6,margin=std::max(9,(a.w-710)/2);
    int width=(a.w-margin*2+gap)/cols-gap;
    int height=clamp((a.body-32)/rows-gap,46, std::min(164,width*3/2));
    int y=a.top+std::max(1,(a.body-29-rows*(height+gap))/2);
    int cw=cols*(width+gap)-gap;
    int start=(a.w-cw)/2;
    constexpr Color inks[]={ink::accent,ink::green,ink::blue,ink::orange};
    int visible=std::max(1,(a.body-26)/(height+gap));
    int firstRow=std::max(0,a.home/cols-visible+1);
    for(int i=0;i<n;++i) {
        auto& route=a.plugins.routes[i];
        int line=i/cols-firstRow;
        if(line<0 || line>=visible) continue;
        Rect r{start+(i%cols)*(width+gap),y+line*(height+gap),width,height};
        bool active=i==a.home;
        int tone=route.id=="settings"?3:i%4;
        int size=clamp(std::min(width*53/100,height*43/100),18,61);
        int cx=r.cx(),cy=r.cy()-(height>70?4:6);
        g.box(r,active?ink::accent:ink::nav,clamp(width/5,11,22));
        if(height>67) g.center({r.x+5,r.y+5,16,16},shortcutLabel(i),11,active?ink::white:ink::dim,Bold);
        g.icon(route.id,cx-size/2+3,cy-size/2+3,size-6,active?ink::white:inks[tone]);
        g.center({r.x+1,r.bottom()-clamp(height/4,16,36)-2,r.w-2,clamp(height/4,16,36)},route.name,
                 clamp((r.w-6)/5,10,17),active?ink::white:ink::text,Bold);
        g.hit(r,"go:"+route.id,route.name,active?1:0);
        if(i<6) a.soft[i]=soft(route.id=="cas"?"CAS":route.name,"go:"+route.id,active);
    }
    auto& focus=a.plugins.routes[a.home];
    int cy=y+(height+gap)*std::min(visible,rows)+13;
    if(cy<a.bottom-3) g.center({6,cy-10,a.w-12,20},focus.hint,a.w>430?15:12,ink::dim);
    if(a.host && n<=4) a.soft[4]=soft("小窗","smallWindow");
    if(n<=5) a.soft[5]=soft("帮助","help");
}
bool homeKey(App& a,const Str& key) {
    int n=count(a.plugins.routes);
    if(arrow(key)) {
        int delta=(key=="up" || key=="down") && n>4?4:1;
        a.home=wrap(a.home+dir(key)*delta,n);
    } else if(key=="exec") a.go(a.plugins.routes[a.home].id);
    else if(key=="help") a.open("help");
    else if(starts(key,"go:")) a.go(key.substr(3));
    else if(key=="optn" || key=="vars" || key=="catalog" || key=="templates") {a.go("cas");a.press(key);}
    else {
        int choice=shortcut(key);
        if(choice>=0 && choice<n) a.go(a.plugins.routes[choice].id);
        else if(textKey(key)) {a.go("cas");a.press(key,a.physical,a.shift);}
    }
    return true;
}
namespace {
Str answer(const App& a,int i) {
    return a.history[i].result.show(a.cas.opts.approximate || a.preview==i);
}
Row answerRow(const App& a,int i) {
    return resultRow(a.history[i].result,a.cas.opts.approximate || a.preview==i);
}
// Measure only the visible tape. Reuse the exact layout when painting so the
// equals sign can sit next to a fraction or matrix without a width estimate.
struct Record {
    int index=0,sourceH=0,answerH=0,noteH=0;
    MathBox source,result;
    int padding=3;
    int height()const {return sourceH+answerH+noteH+padding;}
};
Record measure(const App& a,int index,int room) {
    auto& h=a.history[index];
    Record row;row.index=index;
    row.source=composeMath(readMath(h.source),15,ink::slate);
    row.result=composeMath(answerRow(a,index),17,ink::dark);
    int gap=a.expanded?6:2;
    row.padding=a.expanded?5:3;
    row.sourceH=row.source.height()+gap;
    row.answerH=row.result.height()+gap;
    if(!h.note.empty() && room>=61) row.noteH=15;
    if(row.height()>room) {
        if(room<68) row.noteH=0;
        int available=room-row.noteH-row.padding;
        int original=row.sourceH+row.answerH;
        row.sourceH=clamp(available*row.sourceH/original,16,available-17);
        row.answerH=available-row.sourceH;
        // Keep glyphs at their natural size. Oversized records can be read in
        // the independently scrollable detail page; the editor follows its caret.
    }
    return row;
}
void line(App& a,Rect r,int index,const MathBox& layout,bool output,bool selected,int scroll) {
    auto& h=a.history[index];
    auto& g=a.g;
    bool approx=output && h.result.about(a.cas.opts.approximate || index==a.preview);
    int id=index*2+output;
    if(selected) g.box(r,ink::selected,5);
    int relation=output?17:0;
    Rect field{r.x+5,r.y,r.w-10,r.h};
    bool longLine=layout.w+relation>field.w;
    if(longLine) {field.x+=10;field.w-=20;}
    int limit=std::max(0,layout.w-field.w);
    if(a.page()=="cas") {
        if(longLine && index==count(a.history)-1) a.tape.latestLong=id;
        if(a.tape.panRow==id || selected) {
            a.historyScroll=scroll=clamp(scroll,0,limit);
        }
    }
    if(output && !longLine)
        g.endText(field.right()-layout.w-5,r.cy(),approx?"≈":"=",13,ink::dim,Math);
    g.drawMath(field,layout,scroll,output);
    auto s=output?mathSummary(displayValue(h.result,a.cas.opts.approximate || index==a.preview)):mathSummary(h.source);
    g.hit(r,Str(output?"detail:":"reuse:")+number(index),output?"结果 "+s:"原式 "+s,selected?1:0);
    if(longLine && limit>0) {
        auto edge=[&](bool after) {
            int x=after?r.right()-8:r.x+7;
            int y=r.cy(),sign=after?1:-1;
            g.line(x+3*sign,y,x-2*sign,y-4,ink::accent,2);
            g.line(x+3*sign,y,x-2*sign,y+4,ink::accent,2);
            g.hit({x-8,r.y,16,r.h},Str(after?"panNext:":"panPrev:")+number(id),after?"向右查看":"向左查看");
        };
        if(scroll>0) edge(false);
        if(scroll<limit) edge(true);
    }
}
void starter(App& a,Rect area) {
    if(a.cas.opts.expert || area.h<53) return;
    auto& g=a.g;int width=std::min(area.w-12,480),left=area.cx()-width/2;
    int rowH=std::min(35,area.h-25);
    int y=area.cy()-(rowH+20)/2;
    g.icon("tip",left+1,y+1,14,ink::accent);
    g.text(left+21,y+8,"从常用运算开始",12,ink::dim);
    constexpr int ids[]={11,18,21};
    constexpr const char* labels[]={"解方程","求导","积分"};
    constexpr Color fills[]={ink::tint,ink::mint,ink::peach};
    constexpr Color colors[]={ink::dark,ink::green,ink::orange};
    for(int i=0;i<3;++i) {
        Rect r{left+i*(width+6)/3,y+22,(width+6)/3-6,rowH};
        g.button(r,labels[i],"quick:"+number(ids[i]),fills[i],colors[i],13,8);
    }
}
void drawTape(App& a,Rect area) {
    auto& tape=a.tape;
    int n=count(a.history),k=a.historyCursor;
    auto& g=a.g;
    bool pinned=k<0 && tape.start<0 && tape.panRow<0;
    if(pinned && n && tape.cachedCount==n && tape.cachedMode==a.cas.opts.approximate &&
       tape.cachedPreview==a.preview && area.w==tape.area.w && area.h==tape.area.h &&
       area.x==tape.area.x && area.y==tape.area.y) {
        g.commands.insert(g.commands.end(),tape.marks.begin(),tape.marks.end());
        g.targets.insert(g.targets.end(),tape.hits.begin(),tape.hits.end());
        return;
    }
    tape.cachedCount=-1;tape.marks.clear();tape.hits.clear();
    auto begin=g.commands.size(),hitBase=g.targets.size();
    tape.area=area;tape.latestLong=-1;
    if(!n) {starter(a,area);return;}
    if(area.h<40) return;
    // A scroll gesture anchors a record, not a row count. Variable-height
    // fractions and matrices must never make the next scroll bounce back.
    Vec<Record> rows;
    int used=0;
    auto fill=[&](int anchor,int step) {
        rows.clear();used=0;
        for(int i=anchor;i>=0 && i<n && (rows.empty() || used+40<=area.h);i+=step) {
            auto row=measure(a,i,area.h);
            if(used+row.height()>area.h && !rows.empty()) {
                // Preserve natural row heights. Hide only an older note when
                // that makes room for an entire extra formula and its result.
                if(i<n-1) row.noteH=0;
                // The separator may use one pixel less vertical margin. Never
                // scale a glyph or shorten either of its mathematical extents.
                if(used+row.height()==area.h+1) --row.padding;
                if(used+row.height()>area.h) break;
            }
            used+=row.height();rows.push_back(std::move(row));
        }
        if(step<0) std::reverse(rows.begin(),rows.end());
    };
    if(k>=0 && k/2<tape.first) tape.start=k/2;
    if(tape.start<0) fill(n-1,-1);
    else {
        fill(clamp(tape.start,0,n-1),1);
        if(rows.back().index==n-1) fill(n-1,-1);
    }
    if(k>=0 && rows.back().index<k/2) fill(k/2,-1);
    if(k>=0 && rows.front().index>k/2) fill(k/2,1);
    tape.first=rows.front().index;tape.last=rows.back().index;
    tape.start=tape.last==n-1?-1:tape.first;
    int y=area.y+(tape.first>0 && tape.start<0?std::max(0,area.h-used):0);
    // When the preceding pair is too tall, the previous complete answer can
    // still be read independently. Do not expose a clipped fraction as a value.
    if(tape.first>0 && y-area.y>=26) {
        int i=tape.first-1;
        auto previous=composeMath(answerRow(a,i),17,ink::dark);
        int height=previous.height()+(a.expanded?6:2);
        if(y-area.y>=height+3) {
            line(a,{area.x,y-height-3,area.w,height},i,previous,true,false,
                 tape.panRow==2*i+1?a.historyScroll:0);
            g.line(area.x+1,y-2,area.right()-1,y-2,ink::stroke);
        }
    }
    for(auto& row:rows) {
        int i=row.index;
        y+=row.padding/2;
        Rect source{area.x,y,area.w,row.sourceH},result{area.x,y+row.sourceH,area.w,row.answerH};
        line(a,source,i,row.source,false,k==2*i,tape.panRow==2*i?a.historyScroll:0);
        line(a,result,i,row.result,true,k==2*i+1,tape.panRow==2*i+1?a.historyScroll:0);
        y=result.bottom();
        if(row.noteH) {
            auto note=fitText(a.history[i].note,area.w-12,11);
            a.g.endText(area.right()-5,y+7,note,11,ink::dim);y+=row.noteH;
        }
        y+=row.padding-row.padding/2;
        a.g.line(area.x+1,y-1,area.right()-1,y-1,ink::stroke);
    }
    if(count(rows)<n) {
        int length=std::max(9,area.h*count(rows)/n);
        int start=(area.h-length)*tape.first/std::max(1,n-count(rows));
        a.g.box({area.right()+2,area.y,2,area.h},ink::grid,1);
        a.g.box({area.right()+2,area.y+start,3,length},ink::soft,2);
        a.g.hit({area.right(),area.y,std::min(10,a.w-area.right()),area.h},"tapeRail","滚动计算记录");
    }
    if(pinned && g.commands.size()-begin<=256 && g.targets.size()-hitBase<=40) {
        tape.marks.assign(g.commands.begin()+begin,g.commands.end());
        tape.hits.assign(g.targets.begin()+hitBase,g.targets.end());
        tape.cachedCount=n;tape.cachedMode=a.cas.opts.approximate;tape.cachedPreview=a.preview;
    }
}
}
void paintCas(App& a) {
    auto& g=a.g;
    a.drawHeader("CAS 计算");
    int n=count(a.history),k=a.historyCursor;
    int margin=a.insetFor(1040);
    int gap=a.h<172?2:4;
    int minimumHistory=n?(a.expanded?56:46):0;
    int limit=std::min(210,a.body-2*gap-1);
    // Preserve a short record when possible. A tall live formula takes
    // precedence over history on a short landscape screen.
    if(n && limit>=minimumHistory+90) limit-=minimumHistory;
    int fieldH=a.inputHeight(a.input,limit);
    Rect r{margin,a.bottom-gap-fieldH,a.w-margin*2,fieldH};
    bool slot=!a.input.path.empty() && r.y-a.top>=19 && (n==0 || r.y-a.top>=minimumHistory+18);
    Rect tape{margin,a.top+1,a.w-margin*2,r.y-a.top-gap-1-(slot?13:0)};
    drawTape(a,tape);
    a.fieldBox(r,a.input,a.cas.opts.expert?"输入表达式":"输入算式，按 EXE 计算","exec");
    if(slot) {
        Str name=a.input.label();
        size_t dot=name.find(" · ");
        if(dot!=Str::npos) name.erase(0,dot+4);
        int width=std::min(r.w/2,textWidth(name,11)+13);
        Rect hint{r.right()-width-3,r.y-14,width,15};
        g.box(hint,ink::field,5);g.center(hint,name,11,ink::dark);
    }
    if(k>=0) a.keys({soft("带入","exec",true),soft("返回","exit"),soft("详情","detail:"+number(k/2)),
                     soft(a.cas.opts.approximate?"精确":"近似","toggle"),soft("历史","history")});
    else a.keys({soft("运算","optn",true),soft("模板","templates"),soft("变量","vars"),
                 soft("编辑","edit"),soft("历史","history"),soft("计算","exec",true)});
}
void App::scrollHistory(int steps) {
    int n=count(history);
    if(!n || !steps || (steps<0 && tape.first==0)) return;
    if(steps>0 && tape.last==n-1) return;
    tape.start=clamp(tape.first+steps,0,n-1);
    historyCursor=-1;tape.panRow=-1;historyScroll=0;
}
void App::panHistory(int row,int pixels) {
    if(row<0 || row>=2*count(history)) return;
    if(tape.panRow!=row) {tape.panRow=row;historyScroll=0;}
    historyScroll=clamp(historyScroll+pixels,0,100000);
}
void App::trimHistory() {
    size_t bytes=0;
    for(int i=count(history)-1;i>=0;--i) {
        auto& r=history[i];
        bytes+=r.source.size()+r.result.raw.size()+r.result.exact.size()+r.result.approx.size()+r.note.size();
        if(bytes>768*1024 || count(history)-i>cas.opts.historyLimit) {
            history.erase(history.begin(),history.begin()+i+1);break;
        }
    }
    if(count(drawings)>cas.opts.drawingLimit)
        drawings.erase(drawings.begin(),drawings.end()-cas.opts.drawingLimit);
}
void App::calculate(bool approximate) {
    if(input.empty() && !history.empty()) {
        if(approximate) preview=count(history)-1;
        else input.load(history.back().source);
        return;
    }
    Str s=input.submit();
    if(!input.error.empty()) {say(input.error,true);return;}
    auto result=plugins.calculate(cas,s,true);
    if(!result) {say(result.error,true);return;}
    history.push_back({s,result.value,result.note});trimHistory();historyCursor=-1;historyScroll=0;tape={};
    preview=approximate?count(history)-1:-1;
    input.clear(false);
}
void App::remember(const Str& op) {
    Editor* e=destination();
    Str s;
    if(e && !e->empty() && op!="clear") {
        s=e->submit();if(!e->error.empty()) {say(e->error,true);return;}
    }
    auto v=cas.remember(s,op=="clear"?0:op=="add"?1:-1);
    if(!v) say(v.error,true);
    else say("M = "+mathSummary(displayValue(v.value,cas.opts.approximate)));
}
void App::historyIn(int i,bool result) {
    if(i<0 || i>=count(history)) return;
    Str s=result?answer(*this,i):history[i].source;
    go("cas");input.load(s);
}
bool casKey(App& a,const Str& key) {
    int n=count(a.history);
    int& k=a.historyCursor;
    if(starts(key,"panNext:") || starts(key,"panPrev:")) {
        int id=natural(key.substr(8),2*n-1);
        a.panHistory(id,(starts(key,"panNext:")?1:-1)*a.w/3);
        return true;
    }
    if(starts(key,"reuse:")) {a.historyIn(natural(key.substr(6),n-1),false);return true;}
    if(starts(key,"detail:")) {
        int i=natural(key.substr(7),n-1);
        if(i>=0) {a.historyScroll=0;a.open("detail",i);}
        return true;
    }
    if(key=="history") {
        a.preview=-1;
        if(n) a.open("history",0);
        else a.say("还没有计算记录");
        return true;
    }
    if(starts(key,"quick:")) {int i=natural(key.substr(6),count(Tasks)-1);if(i>=0) a.startGuide(i);return true;}
    if(k>=0) {
        if(key=="clear") {a.back();return true;}
        if(key=="exec") {a.historyIn(k/2,k%2);return true;}
        if(key=="up" || key=="down") {
            k=std::max(0,k+dir(key));if(k==2*n) {k=-1;a.tape={};}
            a.tape.panRow=k;a.historyScroll=0;return true;
        }
        if(key=="home" || key=="end") {a.historyScroll=key=="home"?0:100000;return true;}
        if(key=="left" || key=="right") {a.panHistory(k,dir(key)*a.w/3);return true;}
        k=-1;a.tape={};
    }
    if(a.input.empty() && key=="up" && n) {
        k=2*(a.tape.last<0?n-1:a.tape.last)+1;a.tape.panRow=k;a.historyScroll=0;return true;
    }
    if(a.input.empty() && (key=="left" || key=="right") && a.tape.latestLong>=0) {
        k=a.tape.latestLong;a.panHistory(k,dir(key)*a.w/3);return true;
    }
    if(key=="exec" || key=="approx") {a.calculate(key=="approx" || a.shift);return true;}
    if(textKey(key)) {
        a.preview=-1;a.historyScroll=0;
        if(a.tape.start>=0 || a.tape.panRow>=0) a.tape={};
        if(a.input.empty() && !a.cas.state.ans.raw.empty() && oneOf(key,"txt:* txt:/ txt:+ txt:^ tpl:square tpl:power tpl:inverse"))
            a.input.insert("Ans");
    }
    return false;
}
bool paintHistory(App& a) {
    auto& page=a.screen();auto& g=a.g;int n=count(a.history);
    if(page.id=="history") {
        a.menu("历史 · "+number(n),{});
        a.keys({soft("查看","choose",true),soft("返回","exit"),soft("重用","useInput"),soft("清空","clearHistory"),
                soft("切换","toggle"),soft("删除","delete")});
        return true;
    }
    if(page.id!="detail") return false;
    int i=page.choice;
    a.drawHeader("结果详情");
    if(i>=n) return true;
    auto source=composeMath(readMath(a.history[i].source),16,ink::slate);
    auto result=composeMath(answerRow(a,i),18,ink::dark);
    int pad=a.insetFor(780);
    int first=std::max(32,source.height()+10);
    int second=std::max(37,result.height()+10);
    int noteHeight=a.history[i].note.empty()?0:22;
    int total=first+second+noteHeight+10;
    page.offset=clamp(page.offset,0,std::max(0,total-a.body));
    int y=a.top+4-page.offset;
    a.historyScroll=clamp(a.historyScroll,0,std::max(0,std::max(source.w,result.w)-(a.w-2*pad-30)));
    g.clip({0,a.top,a.w,a.body});
    size_t hits=g.targets.size();
    line(a,{pad,y,a.w-2*pad,first},i,source,false,false,a.historyScroll);
    g.line(pad+3,y+first,a.w-pad-3,y+first,ink::stroke);
    line(a,{pad,y+first+1,a.w-2*pad,second},i,result,true,false,a.historyScroll);
    if(noteHeight) g.text(pad+5,y+first+second+11,a.history[i].note,12,ink::dim,Regular,a.w-2*pad-10);
    g.unclip();
    for(size_t j=hits;j<g.targets.size();++j) {
        auto& b=g.targets[j].box;
        int end=std::min(b.bottom(),a.bottom);b.y=std::max(b.y,a.top);
        b.h=std::max(0,end-b.y);
    }
    g.targets.erase(std::remove_if(g.targets.begin()+hits,g.targets.end(),[](auto& t){return t.box.h==0;}),g.targets.end());
    if(total>a.body) g.box({a.w-pad+2,a.top+a.body*page.offset/total,3,a.body*a.body/total},ink::soft,2);
    a.keys({soft("重用","useInput",true),soft("返回","exit"),soft("切换","toggle"),soft("复制","copy"),
            soft("绘图","plotInput"),soft("删除","delete")});
    return true;
}
bool historyKey(App& a,const Str& key) {
    if(!oneOf(a.page(),"history detail")) return false;
    int n=count(a.history),i=a.page()=="detail"?a.screen().choice:n-a.screen().choice-1;
    if(i<0 || i>=n) return false;
    if(starts(key,"panNext:") || starts(key,"panPrev:")) {
        a.historyScroll=clamp(a.historyScroll+(starts(key,"panNext:")?1:-1)*a.w/3,0,100000);
        return true;
    }
    if(key=="useInput" || key=="exec" || starts(key,"reuse:")) a.historyIn(i,false);
    else if(key=="copy") a.clip(answer(a,i));
    else if(key=="plotInput") {a.go("graph");a.functions[a.curve].load(a.history[i].source);}
    else if(key=="clearHistory") a.open("confirm",0,0,"clearHistory");
    else if(key=="delete") {
        a.history.erase(a.history.begin()+i);a.historyCursor=-1;a.preview=-1;a.tape={};
        if(a.page()=="detail") a.back();
        if(a.history.empty() && a.page()=="history") a.back();
    } else if(key=="left" || key=="right") a.historyScroll=clamp(a.historyScroll+dir(key)*a.w/3,0,100000);
    else if(key=="up" || key=="down") a.screen().offset=std::max(0,a.screen().offset+dir(key)*a.body/2);
    else if(starts(key,"detail:")) a.historyIn(i,true);
    else return false;
    return true;
}
} // namespace arc
