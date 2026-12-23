#include "app.hpp"

namespace arc {
namespace {
int px(Rect r,const Window& w,double x) {
    double t=(x-w.left)/(w.right-w.left);
    return r.x+int(std::max(-4.,std::min(5.,t))*(r.w-1)+.5);
}
int py(Rect r,const Window& w,double y) {
    double t=(w.top-y)/(w.top-w.bottom);
    return r.y+int(std::max(-4.,std::min(5.,t))*(r.h-1)+.5);
}
int sampleX(Rect r,int index,int n){return r.x+index*(r.w-1)/std::max(n-1,1);}
Str curveName(int i){return "Y"+number(i+1);}
Str coord(const Point& p,bool approx) {
    return (p.horizontal.about(approx) || p.vertical.about(approx)?"≈ (":"( ")+mathSummary(displayValue(p.horizontal,approx))+
        ",  "+mathSummary(displayValue(p.vertical,approx))+" )";
}
constexpr const char* Bounds[]={"X 最小","X 最大","Y 最小","Y 最大"};
constexpr const char* Choices[]={"零点","驻点","交点","定积分"};
void windowView(App& a) {
    a.drawHeader("自定视窗");
    int w=a.w,h=a.body/4;
    for(int i=0;i<4;++i) {
        Rect r{7,a.top+h*i,w-14,h-3};
        a.g.box(r,i==a.bound?ink::tint:ink::white,8);
        a.g.text(19,r.cy(),Bounds[i],13,ink::slate,Bold);
        a.g.hit(r,"bound:"+number(i),Bounds[i]);
        Rect f{85,r.y+1,w-100,r.h-2};
        if(i==a.bound) a.plugins.formula(a.g,f,a.limits[i],std::min(18,h-8),"输入值");
        else a.g.expression(f,a.limits[i].row,15,ink::text);
    }
    a.keys({soft("应用","exec",true),soft("取消","exit"),soft("上一项","prev"),soft("下一项","next")});
}
void plotView(App& a) {
    auto& g=a.g;auto& graph=a.graph;auto& win=graph.range;
    a.drawHeader(a.tracing?"坐标追踪":"函数图形");
    int w=a.w, top=a.top, bottom=a.bottom;
    Rect r{0,top+23,w,bottom-top-23};
    g.plotBox=r;
    for(int i=0;i<count(graph.curves);++i) {
        int length=w/count(graph.curves);
        Rect rect{i*length+2,top,length-4,21};
        Color color=ink::palette[i];
        g.box(rect,i==a.curve?ink::nav:ink::white,6);
        g.dot(rect.x+8,rect.cy(),i==a.curve?4:2,color);
        g.text(rect.x+15,rect.cy(),curveName(i)+"="+mathSummary(graph.curves[i].input),12,color,Math,rect.w-18);
        g.hit(rect,"legend:"+number(i),curveName(i)+" "+graph.curves[i].input);
    }
    g.hit(r,"point","追踪图中坐标");
    g.clip(r);
    drawAxes(g,r,win,a.cas.opts.grid);
    for(int i=0;i<count(graph.curves);++i) drawCurve(g,r,win,graph.curves[i].y,ink::palette[i]);
    const Point* point=a.hasTrace && a.tracing?&a.tracePoint:
        a.marker>=0 && a.marker<count(graph.points)?&graph.points[a.marker]:nullptr;
    if(point) {
        drawMarker(g,r,win,point->x,point->y,ink::palette[a.curve],true);
        Str label=coord(*point,a.cas.opts.approximate);
        int width=std::min(w-10,textWidth(label,13)+19);
        int y=py(r,win,point->y)<r.y+33?r.bottom()-28:r.y+4;
        g.box({5,y,width,24},ink::text,7);g.text(13,y+12,label,13,ink::white,Regular,width-13);
    } else if(a.tracing) {
        g.box({5,r.y+5,100,23},ink::text,7);g.text(12,r.y+17,"此处无实值",13,ink::white);
    }
    g.unclip();
    a.keys({soft("函数","exitPlot"),soft("放大","zoomIn"),soft("缩小","zoomOut"),
            soft(a.tracing?"退出":"追踪","trace",a.tracing),soft("视窗","viewMenu"),soft(a.tracing?"坐标":"分析",a.tracing?"table":"analysis",true)});
}
void coordinates(App& a) {
    auto& g=a.g;
    a.drawHeader(curveName(a.curve)+" 坐标表");
    int n=count(a.graph.curves[a.curve].y),i=a.screen().choice;
    int rows=clamp((a.body-23)/24,3,15),start=clamp(i-rows/2,0,n-rows);
    int width=(a.w-34)/2;
    g.text(10,a.top+11,"#",12,ink::dim);
    g.center({26,a.top,width,22},"x",14,ink::dim,Italic);
    g.center({26+width,a.top,width,22},"y",14,ink::dim,Italic);
    for(int j=0;j<rows;++j) {
        int idx=start+j;bool active=i==idx;
        Rect r{6,a.top+23+j*24,a.w-12,23};
        g.box(r,active?ink::tint:ink::white,5);g.hit(r,"coord:"+number(idx),"坐标 "+number(idx));
        g.text(10,r.cy(),number(idx),11,ink::dim);
        auto& limits=a.graph.range;
        Str x="≈"+decimal(limits.left+(limits.right-limits.left)*idx/(n-1),8);
        double val=a.graph.curves[a.curve].y[idx];
        Str y=std::isfinite(val)?"≈"+decimal(val,8):"—";
        if(active && a.hasTrace) {
            auto& p=a.tracePoint;bool d=a.cas.opts.approximate;
            x=(p.horizontal.about(d)?"≈":"")+mathSummary(displayValue(p.horizontal,d));
            y=(p.vertical.about(d)?"≈":"")+mathSummary(displayValue(p.vertical,d));
        }
        g.center({27,r.y,width,r.h},x,13,ink::text,Math);
        g.center({27+width,r.y,width,r.h},y,13,ink::dark,Math);
    }
    a.keys({soft("追踪","exec",true),soft("返回","exit"),soft("切换","toggle"),soft("上页","prev"),soft("下页","next")});
}
}
void drawAxes(Surface& g,const Rect& r,const Window& w,bool grid) {
    g.box(r,ink::white);
    int x=px(r,w,0),y=py(r,w,0);
    if(grid) {
        for(int i=1;i<10;++i) {
            int u=r.x+i*(r.w-1)/10;
            g.line(u,r.y,u,r.bottom()-1,ink::grid);
        }
        for(int i=1;i<6;++i) {
            int v=r.y+i*(r.h-1)/6;
            g.line(r.x,v,r.right()-1,v,ink::grid);
        }
    }
    if(y>=r.y && y<r.bottom()) {
        g.line(r.x,y,r.right()-1,y,ink::soft);
        g.line(r.right()-6,y-3,r.right()-1,y,ink::soft);g.line(r.right()-6,y+3,r.right()-1,y,ink::soft);
    }
    if(x>=r.x && x<r.right()) {
        g.line(x,r.y,x,r.bottom()-1,ink::soft);
        g.line(x,r.y,x-3,r.y+5,ink::soft);g.line(x,r.y,x+3,r.y+5,ink::soft);
    }
    int cy=clamp(y+12,r.y+8,r.bottom()-10);
    g.text(r.x+3,cy,decimal(w.left,5),10,ink::dim,Math);
    g.endText(r.right()-4,cy,decimal(w.right,5),10,ink::dim,Math);
    int cx=clamp(x+5,r.x+7,r.right()-51);
    g.text(cx,r.y+9,decimal(w.top,4),10,ink::dim,Math);
    if(cy<r.bottom()-22 || cx>r.x+50) g.text(cx,r.bottom()-10,decimal(w.bottom,4),10,ink::dim,Math);
}
void drawCurve(Surface& g,const Rect& r,const Window& w,const Vec<double>& values,Color color) {
    int n=count(values);
    for(int i=1;i<n;++i) {
        auto a=values[i-1],b=values[i];
        if(!std::isfinite(a) || !std::isfinite(b)) continue;
        if((a>w.top && b>w.top) || (a<w.bottom && b<w.bottom)) continue;
        // Do not connect samples spanning a pole across the viewport.
        if((a>w.top && b<w.bottom) || (b>w.top && a<w.bottom)) continue;
        if(g.fractional) {
            // Eighths of a pixel on a high-DPI container. SPI remains integer.
            auto y8=[&](double value){
                double t=(w.top-value)/(w.top-w.bottom);
                return 8*r.y+int(std::max(-4.,std::min(5.,t))*8*(r.h-1)+.5);
            };
            auto x8=[&](int j){return 8*r.x+8*j*(r.w-1)/(n-1);};
            g.commands.push_back({Paint::Line,{x8(i-1),y8(a),x8(i),y8(b)},color,2,8,{}});
        } else g.line(sampleX(r,i-1,n),py(r,w,a),sampleX(r,i,n),py(r,w,b),color,2);
    }
}
void drawMarker(Surface& g,const Rect& r,const Window& w,double x,double y,Color color,bool lines) {
    if(!std::isfinite(x) || !std::isfinite(y)) return;
    int u=px(r,w,x),v=py(r,w,y);
    if(lines) {
        for(int i=r.y;i<r.bottom();i+=6) g.line(u,i,u,i+2,ink::soft);
        for(int i=r.x;i<r.right();i+=6) g.line(i,v,i+2,v,ink::soft);
    }
    g.dot(u,v,lines?6:4,ink::white);g.dot(u,v,lines?4:3,color);
}
void App::drawGraph(bool record) {
    Strings sources;
    for(int i=0;i<curveCount;++i) {
        Str source=functions[i].submit();
        if(source.empty()) {curve=i;say("Y"+number(i+1)+"  "+functions[i].error,true);return;}
        sources.push_back(source);
    }
    if(!plugins.plot(graph,cas,sources,cas.opts.lowPower?clamp(w/2,96,220):clamp(w,96,540))) {say(graph.error,true);return;}
    if(record) {
        auto same=[&](auto& d){return d.functions==sources && d.degree==cas.opts.degree && d.complex==cas.opts.complex;};
        drawings.erase(std::remove_if(drawings.begin(),drawings.end(),same),drawings.end());
        drawings.push_back({sources,graph.range,cas.opts.degree,cas.opts.complex});
        trimHistory();
    }
    stack.clear();open("plot");tracing=false;marker=-1;hasTrace=false;traceIndex=count(graph.curves[curve].y)/2;
}
bool App::replot(Window next) {
    if(!next.valid()) {say("视窗范围无效",true);return false;}
    auto prev=graph.range;
    graph.range=next;
    drawGraph();
    if(!notice.empty()) {graph.range=prev;return false;}
    return true;
}
void App::trace(int i) {
    if(graph.curves.empty()) return;
    traceIndex=clamp(i,0,count(graph.curves[curve].y)-1);
    hasTrace=graph.at(cas,curve,traceIndex,tracePoint);
}
void App::startWindow() {
    auto& r=graph.range;
    int i=0;
    for(auto n:{r.left,r.right,r.bottom,r.top}) {
        limits[i].linear=true;limits[i].load(decimal(n,14),false,true);++i;
    }
    bound=0;open("window");
}
void App::analyze(Analysis type,int second) {
    marker=-1;
    if(!plugins.analyze(graph,cas,type,curve,second)) {say(graph.error,true);return;}
    open("analysisResult",0,int(type));
}
void paintGraph(App& a) {
    auto& g=a.g;
    a.drawHeader("图形");
    for(int i=0;i<a.curveCount;++i) {
        int width=std::min(80,(a.w-14)/a.curveCount);
        g.button({7+width*i,a.top+3,width-4,24},curveName(i),"curve:"+number(i),
                 a.curve==i?ink::palette[i]:ink::nav,a.curve==i?ink::white:ink::palette[i],13,8);
    }
    int inputH=a.inputHeight(a.functions[a.curve],std::min(105,a.body-37-(a.curveCount-1)*17));
    int y=a.top+33;
    g.text(12,y+inputH/2,"y =",15,ink::text,Italic);
    a.fieldBox({43,y,a.w-50,inputH},a.functions[a.curve],"例如  sin(x)","exec");
    int available=a.bottom-y-inputH;
    if(a.curveCount==1) {
        if(available>24) g.text(13,y+inputH+15,"F2 增加曲线，F1 绘制",12,ink::dim);
        if(available>68) {
            constexpr const char* samples[]={"sin(x)","x^2","1/x"};
            int width=std::min(420,a.w-18);
            for(int i=0;i<3;++i) {
                Rect r{9+i*width/3,y+inputH+34,width/3-5,27};
                g.button(r,samples[i],"curveExample:"+Str(samples[i]),ink::tint,ink::dark,12);
            }
        }
    } else if(available>=16*(a.curveCount-1)) {
        int hh=std::min(30,available/(a.curveCount-1)),k=0;
        for(int i=0;i<a.curveCount;++i) if(i!=a.curve) {
            Rect r{8,y+inputH+k*hh+2,a.w-16,hh-2};
            g.text(12,r.cy(),curveName(i)+"  "+mathSummary(a.functions[i].source()),clamp(hh-3,10,14),ink::palette[i],Regular,r.w-6);
            g.hit(r,"curve:"+number(i),curveName(i));++k;
        }
    }
    a.keys({soft("绘制","exec",true),soft("新增","addCurve"),soft("删除","delCurve"),soft("示例","sample"),
            soft("模板","templates"),soft("变量","vars")});
}
bool graphKey(App& a,const Str& key) {
    if(key=="exec") a.drawGraph();
    else if(key=="addCurve") {
        if(a.curveCount==4) a.say("最多 4 条曲线",true);
        else {a.curve=a.curveCount++;a.functions[a.curve].clear(false);}
    } else if(key=="delCurve") {
        if(a.curveCount==1) a.functions[0].clear();
        else {
            for(int i=a.curve;i<a.curveCount-1;++i) a.functions[i]=std::move(a.functions[i+1]);
            --a.curveCount;a.curve=std::min(a.curve,a.curveCount-1);
        }
    } else if(starts(key,"curveExample:")) {
        a.functions[a.curve].load(key.substr(13),true,true);
    } else if(key=="sample") {
        static const char* const examples[]={"sin(x)","cos(x)","x^2/4-2","x+2"};
        a.functions[a.curve].load(examples[a.curve],true,true);
    } else if(starts(key,"curve:")) a.curve=natural(key.substr(6),a.curveCount-1,a.curve);
    else if(oneOf(key,"up down") && a.functions[a.curve].path.empty()) a.curve=wrap(a.curve+dir(key),a.curveCount);
    else return false;
    return true;
}
bool paintPlot(App& a) {
    auto& page=a.screen();
    auto& id=page.id;
    if(id=="plot") plotView(a);
    else if(id=="window") windowView(a);
    else if(id=="coordinates") coordinates(a);
    else if(id=="drawings") {
        Menu menu;
        for(int i=count(a.drawings)-1;i>=0;--i) {
            auto& d=a.drawings[i];
            menu.push_back({mathSummary(join(d.functions,"  ·  ")),decimal(d.window.left)+" … "+decimal(d.window.right)+(d.degree?" DEG":" RAD"),"drawing:"+number(i)});
        }
        a.menu("绘图记录",std::move(menu));
    } else if(id=="viewMenu") {
        a.menu("视窗",{{"指定范围","横轴、纵轴的最大与最小值","window"},{"自动适应高度","","fit"},
            {a.cas.opts.grid?"关闭网格":"显示网格","","grid"},{"坐标表","当前曲线的采样点","table"}});
    } else if(id=="analysis") {
        a.menu("分析 "+curveName(a.curve),{{"零点","曲线与横轴相交的位置","analysis:0"},{"驻点","一阶导数为零的点","analysis:1"},
               {"交点","两条曲线相遇的位置","analysis:2"},{"定积分","当前横轴范围内的有向面积","analysis:3"}});
        a.soft[2]=soft("范围","window");
    } else if(id=="intersection") {
        Menu m;for(int i=0;i<a.curveCount;++i) if(i!=a.curve)
            m.push_back({curveName(i),a.graph.curves[i].input,"against:"+number(i)});
        a.menu("选择另一条曲线",std::move(m));
    } else if(id=="analysisResult") {
        auto& g=a.g;int n=count(a.graph.points);bool area=page.arg==3;
        a.drawHeader(Str(Choices[page.arg])+" · "+curveName(a.curve));
        int inset=a.insetFor(660);
        int right=a.w-inset;
        g.text(inset+4,a.top+15,"x  ∈  ["+decimal(a.graph.range.left,7)+", "+decimal(a.graph.range.right,7)+"]",12,ink::dim,Regular,right-inset-67);
        if(area) {
            auto& value=a.graph.area.value;bool d=a.cas.opts.approximate;
            int height=std::min(95,a.body-33);
            g.text(inset+6,a.top+30+height/2,value.about(d)?"≈":"=",16,ink::green);
            g.expression({inset+32,a.top+30,right-inset-36,height},resultRow(value,d),17,ink::dark);
        } else if(n) {
            auto& p=a.graph.points[page.choice];
            bool showNote=a.body>=107;
            int hh=std::min(52,(a.body-(showNote?54:31))/2);
            a.g.endText(right-5,a.top+15,number(page.choice+1)+" / "+number(n),12,ink::dim,Bold);
            for(int j=0;j<2;++j) {
                auto& v=j?p.vertical:p.horizontal;
                int y=a.top+30+j*hh;bool d=a.cas.opts.approximate;
                g.box({inset,y,right-inset,hh-3},ink::white,7);
                g.text(inset+9,y+hh/2-1,Str(j?"y ":"x ")+(v.about(d)?"≈":"="),15,ink::green,Italic);
                g.expression({inset+47,y,right-inset-55,hh-3},resultRow(v,d),16,ink::dark,page.offset);
            }
            if(showNote) g.text(inset+5,a.top+30+2*hh+11,"已核验候选点，有限搜索可能漏解",11,ink::dim,Regular,right-inset-8);
        }
        a.keys({soft(area?"返回":"标记",area?"exit":"exec",true),soft("返回","exit"),
                n>1?soft("上个","left"):SoftKey{},n>1?soft("下个","right"):SoftKey{},{},soft("切换","toggle")});
    } else return false;
    return true;
}
bool plotKey(App& a,const Str& key) {
    auto& page=a.screen();
    if(page.id=="plot") {
        auto w=a.graph.range;
        if(key=="exitPlot") {a.stack.clear();a.tracing=false;}
        else if(key=="trace" || key=="exec") {
            a.tracing=!a.tracing;a.marker=-1;
            if(a.tracing) a.trace(a.traceIndex);
        } else if(starts(key,"legend:")) {
            a.curve=natural(key.substr(7),a.curveCount-1,0);
            if(a.tracing) a.trace(a.traceIndex);
            else a.back();
        } else if(key=="analysis" || key=="viewMenu") a.open(key);
        else if(arrow(key) && a.tracing) {
            if(key=="up" || key=="down") {a.curve=wrap(a.curve+dir(key),a.curveCount);a.trace(a.traceIndex);}
            else a.trace(a.traceIndex+dir(key)*(a.shift?10:1));
        } else if(oneOf(key,"left right up down zoomIn zoomOut txt:+ txt:- txt:0")) {
            if(key=="txt:0") w={};
            else if(arrow(key)) w.change(1,key=="left"?-.15:key=="right"?.15:0,key=="up"?.15:key=="down"?-.15:0);
            else w.change(oneOf(key,"zoomIn txt:+")?.625:1.6);
            a.replot(w);
        } else if(key=="table") {a.trace(a.traceIndex);a.open("coordinates",a.traceIndex);}
        else return true;
    } else if(page.id=="window") {
        if(key=="exec") {
            double values[4];
            for(int i=0;i<4;i++) {
                auto result=a.cas.run(a.limits[i].source(),false);
                if(!result || !asReal(a.cas,result.value.raw,values[i])) {a.bound=i;a.say("请填写有限实数",true);return true;}
            }
            a.replot({values[0],values[1],values[2],values[3]});
        } else if(oneOf(key,"up down prev next")) a.bound=wrap(a.bound+dir(key),4);
        else if(starts(key,"bound:")) a.bound=natural(key.substr(6),3,0);
        else return false;
    } else if(page.id=="analysisResult") {
        int n=count(a.graph.points);
        if(key=="exec" && n) {a.marker=page.choice;a.stack.resize(1);}
        else if(key=="up" || key=="down") page.offset=clamp(page.offset+dir(key)*a.w/3,0,100000);
        else if(n && arrow(key)) {page.choice=wrap(page.choice+dir(key),n);page.offset=0;}
    } else if(page.id=="coordinates") {
        int n=count(a.graph.curves[a.curve].y);
        if(key=="exec" || starts(key,"coord:")) {
            if(starts(key,"coord:")) page.choice=natural(key.substr(6),n-1,page.choice);
            a.trace(page.choice);a.tracing=true;a.stack.resize(1);
        } else if(arrow(key) || key=="next" || key=="prev") {
            page.choice=clamp(page.choice+dir(key)*(arrow(key)?1:5),0,n-1);
            a.trace(page.choice);
        }
    } else return false;
    return true;
}
} // namespace arc
