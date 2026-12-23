#include "app.hpp"

namespace arc {
void App::editCell(bool preserve) {
    cellEditing=true;
    cell.linear=cas.opts.linear;
    cell.load(preserve?sheet.source(sheet.row,sheet.col):Str(),false);
}
bool App::writeCell(bool right) {
    Str text=cell.empty()?Str():cell.submit();
    if(!cell.error.empty()) {say(cell.error,true);return false;}
    int row=sheet.row,col=sheet.col;
    if(!sheet.write(text,true,right) || !sheet.recalc(cas)) {say(sheet.error,true);return false;}
    cellEditing=false;
    if(row<count(sheet.values) && !sheet.values[row][col].error.empty()) {
        sheet.row=row;sheet.col=col;
        say(sheet.address()+"  "+sheet.values[row][col].error,true);
    }
    return true;
}
bool App::tableAction(const Str& action) {
    if(!sheet.edit(cas,action)) {say(sheet.error,true);return false;}
    stack.clear();cellEditing=false;
    if(!sheet.recalc(cas)) {say(sheet.error,true);return false;}
    return true;
}
void App::statistics(int task) {
    if(!plugins.statistics || !plugins.statistics(sheet,cas,task)) {say(sheet.error,true);return;}
    statTask=task;stack.clear();open("report");
}
void App::copyMetric(bool insert) {
    int index=screen().choice;
    if(index<0 || index>=count(sheet.report.metrics)) return;
    auto& v=sheet.report.metrics[index].value;
    if(v.raw.empty()) {say("该统计量未定义",true);return;}
    auto text=v.show(cas.opts.approximate);
    if(insert) {go("cas");input.load(text);}
    else clip(text);
}
void paintStats(App& a) {
    auto& g=a.g;auto& state=a.sheet;
    a.drawHeader("统计");
    int ncols=state.frequency?3:2;
    int margin=5,indexWidth=30,header=21;
    int fieldH=a.cellEditing?a.inputHeight(a.cell,std::min(84,a.body-header-28)):27;
    int available=std::max(17,a.body-fieldH-header-5);
    int rows=clamp(available/23,1,MaxRows);
    int height=std::min(30,available/rows);
    int start=clamp(state.row-rows+1,0,MaxRows-rows);
    auto slot=[&](int col,int y,int hh) {
        int area=a.w-indexWidth-2*margin;
        int x=indexWidth+margin+col*area/ncols;
        return Rect{x,y,(col+1)*area/ncols-col*area/ncols-2,hh};
    };
    for(int c=0;c<ncols;++c) {
        auto r=slot(c,a.top,header-1);
        g.button(r,c==2?"F  频数":Str(1,"XY"[c]),"column:"+number(c),c==state.col?ink::focus:ink::nav,ink::dark,12,5);
    }
    for(int k=0;k<rows;++k) {
        int row=start+k,y=a.top+header+k*height;
        g.center({2,y,indexWidth,height-1},number(row+1),11,state.row==row?ink::dark:ink::soft,Math);
        for(int c=0;c<ncols;++c) {
            auto r=slot(c,y,height-1);
            bool active=c==state.col && row==state.row;
            g.box(r,active?ink::accent:ink::white,4);
            if(active) g.box(r.inset(2),ink::tint,3);
            Str id=address(row,c);
            Str text;
            Color color=ink::text;
            if(row<count(state.values)) {
                auto& cell=state.values[row][c];
                auto& v=cell.value;
                if(!cell.error.empty()) {text="! "+cell.error;color=ink::red;}
                else text=(v.about(a.cas.opts.approximate)?"≈":"")+mathSummary(displayValue(v,a.cas.opts.approximate));
            }
            if(c==2 && text.empty() && row<count(state.rows)) {color=ink::soft;text="1";}
            int font=clamp(height-8,11,15);
            auto display=fitText(text,r.w-10,font,Math);
            g.endText(r.right()-6,r.cy(),display,font,color,Math);
            g.hit(r,"cell:"+number(3*row+c),id+" "+text);
        }
    }
    int y=a.bottom-fieldH-3;
    g.text(6,(a.bottom+y)/2,state.address(),12,ink::green,Bold);
    if(a.cellEditing) a.fieldBox({39,y,a.w-46,a.bottom-y-2},a.cell,"输入数据或公式","exec");
    else {
        Rect r{39,y,a.w-46,a.bottom-y-2};
        g.box(r,ink::nav,7);
        Str content=state.source(state.row,state.col);
        g.text(r.x+8,r.cy(),content.empty()?"键入数值，EXE 换行":content,13,content.empty()?ink::dim:ink::text,Regular,r.w-12);
        g.hit(r,"modify","编辑单元格");
    }
    if(a.cellEditing) a.keys({soft("运算","optn"),soft("取消","exit"),soft("变量","vars"),soft("编辑","edit"),soft("模板","templates"),soft("写入","exec",true)});
    else a.keys({soft("统计","summaries",true),soft("回归","regress"),soft("表格","manage"),soft("修改","modify"),
                 soft("模板","templates"),soft("写入","exec")});
}
bool statsKey(App& a,const Str& key) {
    auto& s=a.sheet;
    if(starts(key,"cell:") || starts(key,"column:")) {
        int index=natural(key.substr(key.find(':')+1),MaxRows*3-1,0);
        int row=starts(key,"cell:")?index/3:0,col=index%3;
        if(!s.frequency && col==2) return true;
        if(s.row==row && s.col==col && starts(key,"cell:")) {if(!a.cellEditing) a.editCell(true);return true;}
        if(a.cellEditing && !a.writeCell()) return true;
        s.row=row;s.col=col;
    } else if(a.cellEditing) {
        if(key=="exec") return a.writeCell(),true;
        if(key=="next" && a.cell.path.empty()) return a.writeCell(true),true;
        return false;
    } else if(oneOf(key,"summaries regress manage")) a.open(key);
    else if(key=="modify" || key=="exec") a.editCell(true);
    else if(key=="undo") a.tableAction("undo");
    else if(key=="clear" || key=="delete" || key=="forward" || key=="cut") {
        if(key=="cut") a.clip(s.source(s.row,s.col));
        if(!s.write("",false) || !s.recalc(a.cas)) a.say(s.error,true);
    } else if(key=="copy") a.clip(s.source(s.row,s.col));
    else if(key=="paste" || starts(key,"paste:")) {
        auto text=key=="paste"?a.clipboard:key.substr(6);
        if(text.empty()) a.say("剪贴板为空");
        else if(!s.paste(text) || !s.recalc(a.cas)) a.say(s.error,true);
    } else if(key=="up" || key=="down") s.row=clamp(s.row+dir(key),0,MaxRows-1);
    else if(oneOf(key,"left right next prev")) s.col=wrap(s.col+dir(key),s.frequency?3:2);
    else if(key=="home" || key=="end") s.row=key=="home"?0:std::max(0,count(s.rows)-1);
    else if(textKey(key) || oneOf(key,"optn vars templates catalog compact")) {a.editCell(false);return false;}
    else return false;
    return true;
}
namespace {
void chart(App& a) {
    auto& g=a.g;auto& r=a.sheet.report;
    int index=a.screen().choice;
    a.drawHeader(r.one?"箱线图":r.formula.empty()?"散点图":"回归图");
    Rect frame{7,a.top+24,a.w-14,a.body-31};
    g.clip(frame);
    if(r.one) {
        g.box(frame,ink::white,7);
        auto x=[&](double v){return frame.x+int((v-r.range.left)/(r.range.right-r.range.left)*frame.w);};
        auto& b=r.box;
        int y=frame.cy(),top=y-20,bottom=y+20;
        g.line(x(b[0]),y,x(b[4]),y,ink::green,2);
        for(int j:{0,4}) g.line(x(b[j]),y-11,x(b[j]),y+11,ink::green,2);
        g.box({x(b[1]),top,std::max(1,x(b[3])-x(b[1])),41},ink::green,2);
        g.box({x(b[1])+2,top+2,x(b[3])-x(b[1])-4,37},ink::mint,1);
        g.line(x(b[2]),top,x(b[2]),bottom,ink::dark,2);
        for(int j=0;j<5;++j) {
            g.dot(x(b[j]),y,j==index?5:3,j==index?ink::accent:ink::green);
            auto v=decimal(b[j],5);g.center({x(b[j])-23,j%2?bottom+3:top-23,46,19},v,11,ink::dim,Math);
            g.hit({x(b[j])-11,y-22,22,44},"mark:"+number(j),v);
        }
    } else {
        drawAxes(g,frame,r.range,a.cas.opts.grid);
        if(!r.fit.empty()) drawCurve(g,frame,r.range,r.fit,ink::accent);
        for(int j=0;j<count(r.x);++j) {
            drawMarker(g,frame,r.range,r.x[j],r.y[j],ink::green,false);
            int x=frame.x+int((r.x[j]-r.range.left)*(frame.w-1)/(r.range.right-r.range.left));
            int y=frame.y+int((r.range.top-r.y[j])*(frame.h-1)/(r.range.top-r.range.bottom));
            g.hit({x-9,y-9,18,18},"mark:"+number(j),"点 "+number(j+1));
        }
        drawMarker(g,frame,r.range,r.x[index],r.y[index],ink::red,true);
    }
    g.unclip();
    Str label;
    if(r.one) {
        auto& m=r.metrics[r.metrics.size()-5+index];
        label=m.label+"  "+mathSummary(displayValue(m.value,a.cas.opts.approximate));
    } else label=number(index+1)+" / "+number(count(r.x))+"    ≈ ("+decimal(r.x[index],10)+", "+decimal(r.y[index],10)+")";
    g.text(12,a.top+12,label,13,ink::dark,Bold,a.w-24);
    a.keys({soft("返回","exit"),soft("上个","left"),soft("下个","right")});
}
}
bool paintReport(App& a) {
    auto& p=a.screen(); auto& r=a.sheet.report;
    if(p.id=="summaries") a.menu("描述统计",{{"单变量统计 · X","均值、方差、四分位数","stats:0"},
                                         {"单变量统计 · Y","只读取 Y 列","stats:1"},{"双变量统计","相关系数和协方差","stats:2"}});
    else if(p.id=="regress") {
        Menu m;for(int i=0;i<7;++i) m.push_back({Models[i],"y = "+Str(ModelForms[i]),"stats:"+number(i+3)});
        a.menu("选择回归模型",std::move(m));
    } else if(p.id=="manage") {
        a.menu("表格操作",{{"载入示例","四对样本数据","sheet:example"},{a.sheet.frequency?"隐藏频数列":"显示频数列","不填频数时计 1 次","sheet:frequency"},
            {"向下填充","按行自动调整引用","sheet:fill"},{"插入行","","sheet:insert"},{"删除行","","sheet:remove"},
            {"按当前列升序","","sheet:ascending"},{"按当前列降序","","sheet:descending"},{"清空当前列","","sheet:column"},
            {"清空表格","","sheet:clear"},{"撤销表格操作","","sheet:undo"}});
    } else if(p.id=="report") {
        Menu m;int i=0;
        for(auto& stat:r.metrics) {
            auto& v=stat.value;
            Str value=(v.about(a.cas.opts.approximate)?"≈ ":"")+mathSummary(displayValue(v,a.cas.opts.approximate));
            m.push_back({stat.label,{},"metric:"+number(i),value});
            ++i;
        }
        a.menu(r.title,std::move(m));
        if(a.statTask>=3) {
            a.g.center({a.insetFor(780),a.top,a.w-2*a.insetFor(780),23},
                       "y = "+Str(ModelForms[a.statTask-3]),13,ink::dark,Math);
        }
        a.keys({soft("详情","choose",true),soft("返回","exit"),soft("切换","toggle"),soft("复制","copy"),
                soft("带入","bring"),soft("图表","chart")});
    } else if(p.id=="metric") {
        auto& stat=r.metrics[p.choice];a.drawHeader(stat.label);
        const auto& v=stat.value;bool d=a.cas.opts.approximate;
        a.g.text(10,a.top+a.body/2,v.about(d)?"≈":"=",18,ink::green);
        a.g.expression({34,a.top+6,a.w-47,a.body-12},resultRow(v,d),21,ink::dark,p.offset);
        a.keys({soft("带入","bring",true),soft("返回","exit"),soft("切换","toggle"),soft("复制","copy")});
    } else if(p.id=="chart") chart(a);
    else return false;
    return true;
}
bool reportKey(App& a,const Str& key) {
    if(a.page()=="chart") {
        int n=a.sheet.report.one?5:count(a.sheet.report.x);
        if(arrow(key)) a.screen().choice=wrap(a.screen().choice+dir(key),n);
        if(starts(key,"mark:")) a.screen().choice=natural(key.substr(5),n-1,0);
        return true;
    }
    if(!oneOf(a.page(),"report metric")) return false;
    if(key=="chart") {
        auto& report=a.sheet.report;
        if(!report.range.valid()) a.say("数据超出图表范围",true);
        else a.open("chart");
    } else if(key=="copy" || key=="bring" || key=="exec") a.copyMetric(key!="copy");
    else if(a.page()=="metric" && arrow(key)) a.screen().offset=std::max(0,a.screen().offset+dir(key)*a.w/3);
    else return false;
    return true;
}
} // namespace arc
