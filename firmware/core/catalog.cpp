#include "app.hpp"

namespace arc {
namespace {
const char* const Help[][2]={
    {"从第一个算式开始","按 1 进入 CAS。用分数键填分子，按下键填分母。按 EXE 计算，再按 S⇔D 切换精确与近似。"},
    {"求导、积分和方程","在 CAS 按 F1 选运算，按 F3 载入示例。逐项修改，按 EXE 到下一项。最后一项按 EXE 计算。"},
    {"自然书写","F2 选模板。左右键进出空框，上下键换行。DEL 从模板右侧进入修改。先写 x+2 再按右括号可以补齐一对括号。"},
    {"变量与存储","用 a:=3 保存变量，f(x):=x^2 定义函数。F3 查变量与科学常数。Ans 保留上次的精确值，M+ 累加到存储器。"},
    {"图形与分析","在图形页按 F4 载入示例，F1 绘制。方向键平移，F2、F3 缩放。按 F4 追踪，再按 F6 看坐标表。退出追踪后 F6 分析。"},
    {"表格与统计","输入数字后按 EXE 换行。Y1 可填 2*X1+1。按表格选择向下填充。统计时按行配对，频数须是正整数。"},
    {"专业输入","设置可选单行、专业或复数域。等号写等式，EXE 执行。用 * 表示相乘，^ 表示幂，[1,2;3,4] 表示矩阵。"},
    {"结果与误差","符号积分给出一个原函数。≈ 是数值近似。图形仅作有限采样，极点附近可能断开，未找到数值解不能证明无解。"},
    {"按键与返回","F1 至 F6 对应底栏。SHIFT 用紫色小字，ALPHA 输字母，连按两次锁定。MENU 回主菜单，EXIT 返回或停止计算。"},
    {"关于弧光 CAS Lite","弧光 CAS Lite  v0.0.7\nJREion & 青尘工作室\nGiac / KhiCAS 1.9 · GPLv3\n离线运算，算式留在本机。"}
};
constexpr const char* ExtraMatrix[]={"添加末行","添加末列","删除末行","删除末列"};
constexpr const char* ExtraMark[]={"+行","+列","−行","−列"};
constexpr const char* Edits[][2]={
    {"撤销","undo"},{"重做","redo"},{"全选","selectAll"},{"选择当前参数","selectSlot"},
    {"剪切","cut"},{"复制","copy"},{"粘贴","paste"},{"跳到模板前","before"},{"跳到模板后","after"}
};
const char* const symbols[]={"pi","e","inf","i","Ans","M",":=","=","!=","<",">","<=",">=","'","_","[","]",";",",","!","%","*","/","^"," "};
const char* const SymbolNames[]={"π  圆周率","e  自然常数","∞  无穷大","i  虚数单位","Ans  上次结果","M  存储器"};
int indexOf(const Str& key,int maximum) {
    auto colon=key.find(':');
    return colon==Str::npos?-1:natural(key.substr(colon+1),maximum);
}
int actualTask(const App& a) {
    int i=a.stack.back().choice;
    if(i<0 || i>=count(a.items)) return -1;
    return indexOf(a.items[i].command,count(Tasks)-1);
}
void guideView(App& app) {
    auto& guide=app.guide;auto& t=Tasks[guide.task];int i=guide.index;
    auto& g=app.g;
    int n=count(guide.fields),left=app.insetFor(640),width=app.w-2*left;
    auto fields=split(t.fields,' ');
    app.drawHeader(t.label);
    int natural=app.inputHeight(guide.fields[i],180);
    bool tabs=n>1 && app.body>=std::max(112,natural+61);
    bool hint=app.body>=std::max(93,natural+61+(tabs?32:0));
    int labels=app.body<100?20:26,head=hint?28:0,foot=tabs?32:0;
    int cap=std::min(180,app.body-head-foot-labels-6);
    int input=std::min(natural,cap);
    int content=head+labels+input+foot;
    int top=app.top+std::max(2,(app.body-content)/2);
    if(hint) {
        g.icon("tip",left+3,top+5,15,ink::accent);
        g.text(left+25,top+13,t.hint,12,ink::dim,Regular,width-30);
    }
    int titleY=top+head+labels/2;
    g.text(left+4,titleY,fields[i],13,ink::text,Bold);
    g.endText(left+width-4,titleY,number(i+1)+" / "+number(n),12,ink::dim,Math);
    int y=top+head+labels;
    app.fieldBox({left,y,width,input},guide.fields[i],"例如  "+split(t.example,'|')[i],"exec");
    if(tabs) for(int j=0;j<n;++j) {
        Rect r{left+j*(width+4)/n,y+input+7,(width+4)/n-4,24};
        bool ready=!guide.fields[j].empty();
        g.button(r,fields[j],"slot:"+number(j),i==j?ink::accent:ready?ink::mint:ink::nav,
                 i==j?ink::white:ready?ink::green:ink::dim,clamp((r.w-2)/std::max(1,count(fields[j])/3),10,12));
    }
    app.keys({soft(i+1==n?app.route=="cas"?"计算":"完成":"下一项","exec",true),
              soft(i?"上一步":"取消","exit"),soft("示例","example"),soft("模板","templates"),soft("变量","vars"),soft("插入","finish")});
}
// Compact template diagrams are centered on the same 44 by 32 coordinate grid.
void templateMark(Surface& g,Rect r,int index,Color ink) {
    int w=std::min({44,r.w-7,(r.h-6)*44/32});
    int h=w*32/44;
    int x0=r.cx()-w/2,y0=r.cy()-h/2;
    auto x=[&](int a){return x0+(w*a+22)/44;};
    auto y=[&](int a){return y0+(h*a+16)/32;};
    auto line=[&](int a,int b,int c,int d){g.line(x(a),y(b),x(c),y(d),ink);};
    auto box=[&](int a,int b,int c=9,int d=10) {
        line(a,b,a+c,b);line(a,b,a,b+d);line(a+c,b,a+c,b+d);line(a,b+d,a+c,b+d);
    };
    auto label=[&](int a,int b,const Str& s,int size=15){g.text(x(a),y(b),s,std::max(8,size*w/44),ink,Math);};
    auto fraction=[&](int cx){box(cx-5,2,10,10);line(cx-9,16,cx+9,16);box(cx-5,20,10,10);};
    switch(index) {
    case 0:fraction(22);break;
    case 1:case 14:case 15:
        line(6,17,10,15);line(10,15,14,26);line(14,26,20,5);line(20,5,39,5);box(23,11,11,12);
        if(index==14) label(4,8,"3",12);
        if(index==15) box(4,3,7,8);
        break;
    case 2:case 13:case 19:
        box(10,index==19?5:12,13,15);
        if(index==13) label(26,9,"3",15);else box(26,index==19?19:3,8,9);
        break;
    case 3:case 7:
        label(3,16,"∫",27);box(18,11);label(29,17,"dx",12);
        if(index==3) {box(18,1,6,6);box(8,25,6,6);}
        break;
    case 4:case 8:case 9:{
        Str d=index==9?"∂":"d";label(9,8,d,13);line(2,16,24,16);label(4,24,d+"x",13);box(29,10,10,12);
        if(index==8) {box(17,1,6,6);box(18,20,6,6);}
        break;}
    case 5: label(1,11,"lim",15);box(3,22,6,6);label(11,24,"→",11);box(20,22,6,6);box(30,8);break;
    case 6:case 22:{
        int t=index==6?4:9,b=32-t;
        line(11,t,6,t);line(6,t,6,b);line(6,b,11,b);line(33,t,38,t);line(38,t,38,b);line(38,b,33,b);
        if(index==6) for(int j=0;j<4;++j) box(12+j%2*12,7+j/2*11,8,7);
        else for(int j=0;j<3;++j) box(10+j*9,13,6,6);
        break;}
    case 10:case 11:
        label(7,16,index==10?"Σ":"Π",18);box(11,1,6,5);box(11,26,6,5);box(27,11);break;
    case 12:box(3,9,10,13);fraction(28);break;
    case 16:line(10,5,10,27);line(34,5,34,27);box(16,10,12,12);break;
    case 17:label(18,8,"1",15);line(11,16,33,16);box(16,20,12,10);break;
    case 18:box(10,9,12,14);label(26,16,"!",21);break;
    case 20:label(0,14,"log",13);box(21,21,6,8);box(31,9);break;
    case 21:case 23:
        label(0,16,"{",25);
        for(int j=0;j<2;++j) {
            box(13,5+j*15,8,8);
            if(index==21) {line(26,9+j*15,39,9+j*15);}
            else {label(23,9+j*15,"=",11);box(33,5+j*15,7,8);}
        }
        break;
    }
}
int templateColumns(const App& a,bool matrix) {
    if(a.w>=640 && a.body<160) return matrix?14:12;
    if(a.body<120 && !matrix) return 8;
    if(a.w<285 && a.body>=180) return 4;
    return matrix?7:6;
}
void templatesView(App& a) {
    auto& g=a.g;
    int extra=a.destination() && a.destination()->matrix()?4:0;
    int cols=templateColumns(a,extra!=0),rows=(24+extra)/cols;
    auto& choice=a.screen().choice;
    choice=clamp(choice,0,23+extra);
    a.caption=choice<extra?ExtraMatrix[choice]:Templates[choice-extra].label;
    a.drawHeader("数学模板");
    int left=a.insetFor(720),width=a.w-2*left;
    int height=std::min(77,(a.body-4)/rows);
    int top=a.top+(a.body-height*rows)/2;
    for(int i=0;i<24+extra;++i) {
        int x=i%cols;
        Rect r{left+x*(width+4)/cols,top+i/cols*height,(width+4)/cols-4,height-3};
        bool active=i==choice;
        g.box(r,active?ink::accent:ink::nav,7);
        Str name=i<extra?ExtraMatrix[i]:Templates[i-extra].label;
        if(i<extra) g.center(r,ExtraMark[i],13,active?ink::white:ink::green,Bold);
        else templateMark(g,r,i-extra,active?ink::white:ink::slate);
        g.hit(r,"tplpick:"+number(i),name);
    }
    a.keys({soft("选择","exec",true),soft("返回","exit")});
}
void message(App& a,const Str& title,const Str& text) {
    a.drawHeader(title);
    auto& g=a.g;int y=a.top+15,width=a.w-32;
    int size=clamp(a.w/23,13,17);
    Strings lines;
    for(auto& s:split(text,'\n')) {
        Str line;
        for(int i=0;i<count(s);) {
            int from=i;rune(s,i);
            Str part=s.substr(from,i-from);
            if(textWidth(line+part,size)>width) {lines.push_back(line);line.clear();}
            line+=part;
        }
        lines.push_back(line);
    }
    int pageSize=std::max(1,a.body/(size+7));
    int& offset=a.screen().choice;
    offset=clamp(offset,0,std::max(0,count(lines)-pageSize));
    for(int i=offset;i<std::min(count(lines),offset+pageSize);++i) {
        g.text(16,y,lines[i],size,i==0?ink::dark:ink::text);
        y+=size+7;
    }
    a.keys({soft("返回","exit",true)});
}
}

void App::startGuide(int id) {
    if(id<0 || id>=count(Tasks) || !destination()) return;
    Editor* dest=destination();
    closeToField();
    auto& t=Tasks[id];auto samples=split(t.example,'|'),names=split(t.fields,' ');
    if(cas.opts.expert || page()=="guide") {
        if(!dest->selection() && !dest->empty() && dest->path.empty()) dest->select();
        dest->insertTask(t,Strings(names.size()));return;
    }
    guide={};guide.task=id;
    for(int i=0;i<count(names);++i) {
        Editor e;e.linear=cas.opts.linear;
        if(!i) e.load(dest->selection()?dest->selected():dest->source(),false,true);
        else if(has(names[i],"变量") || has(names[i],"未知数") || starts(names[i],"因变量"))
            e.load(samples[i],false,true);
        guide.fields.push_back(std::move(e));
    }
    open("guide");
}
void App::finishGuide(bool run) {
    auto& t=Tasks[guide.task];Strings args;auto names=split(t.fields,' ');
    for(int i=0;i<count(guide.fields);++i) {
        auto& field=guide.fields[i];
        if(!field.linear && field.empty() &&
            ((Str(t.name)=="diff" && i==2) || (Str(t.name)=="integrate" && i>=2 &&
               guide.fields[2].empty() && guide.fields[3].empty()))) break;
        auto s=field.submit();
        if(s.empty()) {guide.index=i;say("请填写"+names[i],true);return;}
        args.push_back(s);
    }
    stack.pop_back();auto* dest=destination();
    if(!dest) return;
    bool selected=dest->selection();
    if(!selected) dest->load(taskCall(t,args));
    else dest->insertTask(t,args);
    if(run && !selected && page()=="cas") calculate();
}
void App::softKeyboard(int deck) {
    static const char* const pads[]={
        "7 8 9 ÷ ( ) 4 5 6 × x ⌫ 1 2 3 − . AC 0 π + = ← →",
        "a b c d e f g h i j k l m n o p q r s t u v w x y z , _ ← →",
        "sin cos tan ln log exp asin acos atan √ x² xⁿ Ans M ∞ e i ! [ ] ; , ← →"
    };
    auto cells=split(pads[deck],' ');
    int rows=count(cells)/6;
    drawHeader("屏内键盘");
    if(auto* e=destination()) fieldBox({6,top+1,w-12,35},*e);
    int size=(body-40)/rows;
    for(int i=0;i<count(cells);++i) {
        Str label=cells[i],action="txt:"+label;
        if(oneOf(label,"sin cos tan ln exp Ans M")) action="tpl:"+label;
        if(label=="√") action="tpl:sqrt";
        if(label=="log") action="tpl:log10";
        if(label=="x²") action="tpl:square";
        if(label=="xⁿ") action="tpl:power";
        if(label=="π") action="tpl:pi";
        if(label=="→") action="right";
        if(label=="←") action="left";
        if(label=="⌫") action="delete";
        if(label=="AC") action="clear";
        if(label=="÷") action="txt:/";
        g.button({6+(i%6)*(w-10)/6,top+39+(i/6)*size,(w-10)/6-3,size-2},label,action,
                 ink::white,ink::text,clamp(size-5,10,15),6);
    }
    keys({arc::soft("完成","exit",true),arc::soft(deck==2?"数字":"函数","deck:2"),arc::soft("字母","deck:1"),
          arc::soft("模板","templates"),arc::soft("符号","symbols"),arc::soft("编辑","edit")});
}
bool paintTools(App& a) {
    auto& p=a.screen(); auto& id=p.id;
    Menu options;
    if(id=="groups") {
        for(int i=0;i<count(Groups);++i) {
            static const char* const hints[]={"化简、展开、因式分解、代入","方程组、不等式、微分方程","求导、积分、极限、求和","矩阵运算、特征值、向量积","根式、对数、三角与分段函数","排列组合、平均数与方差","近似、实部与虚部"};
            options.push_back({Groups[i],hints[i],"group:"+number(i)});
        }
        a.menu("选择运算",std::move(options));
    } else if(id=="tasks" || id=="catalog") {
        bool flat=id=="catalog";
        for(int j=0;j<count(Tasks);++j) {
            auto& t=Tasks[j];
            if(!flat && t.group!=p.arg) continue;
            options.push_back({flat?Str(t.name)+"  "+t.label:t.label,a.cas.opts.expert?t.fields:t.hint,"task:"+number(j)});
        }
        if(flat) std::sort(options.begin(),options.end(),[](auto& x,auto& y){return x.label<y.label;});
        a.menu(flat?"函数目录":Groups[p.arg],std::move(options));
        a.keys({soft(flat || a.cas.opts.expert?"插入":"填写","choose",true),soft("返回","exit"),soft("示例","example"),
                soft("模板","blank"),soft("说明","explain")});
    } else if(id=="guide") guideView(a);
    else if(id=="templates") templatesView(a);
    else if(id=="keyboard") a.softKeyboard(p.choice);
    else if(id=="matrix") {
        a.drawHeader("矩阵大小");
        int width=std::min(a.w-22,360),left=(a.w-width)/2,row=std::min(48,a.body/2-4);
        for(int j=0;j<2;++j) {
            int y=a.top+a.body/2+(j-1)*row;
            a.g.box({left,y,width,row-3},j==p.choice?ink::tint:ink::white,9);
            a.g.text(left+12,y+row/2,j?"列数":"行数",14,ink::text,Bold);
            a.g.button({left+width-142,y+5,36,row-13},"−","dec:"+number(j),ink::white,ink::accent,18);
            a.g.center({left+width-105,y,58,row},number(j?a.matrixCols:a.matrixRows),16,ink::text,Bold);
            a.g.button({left+width-44,y+5,36,row-13},"+","inc:"+number(j),ink::white,ink::accent,18);
        }
        a.keys({soft("插入","exec",true),soft("取消","exit"),soft("行列","down")});
    } else if(id=="vars") {
        options={{"科学常数","46 个 SI 数值，按类别选择","constantGroups"},{"常量、符号和不等式","π、e、∞、Ans 和比较符","symbols"},
                 {"变量假设","正负、非零、整数与实数","assumptions"},{"定义函数","把当前算式保存为 f(x)","define"},
                 {"存储器 M","当前值  "+mathSummary(displayValue(a.cas.state.memory,a.cas.opts.approximate)),"memory"},
                 {"上次结果 Ans",mathSummary(displayValue(a.cas.state.ans,a.cas.opts.approximate)),"atom:Ans"}};
        for(auto& b:a.cas.state.bindings) {
            Str name=b.name+(b.params.empty()?Str():"("+join(b.params)+")");
            options.push_back({mathSummary(name),mathSummary(displayValue(b.value,a.cas.opts.approximate)),"variable:"+b.name});
        }
        for(auto& flag:a.cas.state.assumptions) options.push_back({mathSummary(flag.name),flag.flag,"variable:"+flag.name});
        a.menu("变量与存储",std::move(options));
        a.soft[5]=soft("清除","purge");
    } else if(id=="memory") {
        a.menu("存储器 M",{{"取出 M",mathSummary(displayValue(a.cas.state.memory,false)),"atom:M"},{"累加 M+","","memory:add"},
                          {"累减 M−","","memory:subtract"},{"清空 MC","","memory:clear"}});
    } else if(id=="symbols") {
        for(int i=0;i<count(symbols);++i)
            options.push_back({i<count(SymbolNames)?SymbolNames[i]:Str(symbols[i])==" "?"空格":symbols[i],{},"symbol:"+number(i)});
        a.menu("常量与符号",std::move(options));
    } else if(id=="assumptions") {
        for(int i=0;i<count(Flags);++i) options.push_back({FlagLabels[i],"assume(x,"+Str(Flags[i])+")","assume:"+number(i)});
        options.push_back({"清除假设和赋值","clear(x)","assume:6"});
        a.menu("变量假设",std::move(options));
    } else if(id=="edit") {
        for(auto& command:Edits) options.push_back({command[0],{},"edit:"+Str(command[1])});
        a.menu("编辑算式",std::move(options));
    } else if(id=="help") {
        for(int i=0;i<count(Help);++i) if(i!=5 || a.plugins.statistics)
            options.push_back({Help[i][0],{},"topic:"+number(i)});
        a.menu("使用帮助",std::move(options));
    } else if(id=="message") {
        auto text=split(p.data,'|');
        message(a,text.front(),text.size()>1?text[1]:"");
    } else if(id=="confirm") {
        Str what=p.data=="reset"?"将清空历史、草稿、表格、变量、Ans 与 M，保留设置。":
                 p.data=="clearHistory"?"将清空全部计算历史，保留变量。":
                 p.data=="capacity"?"将移除最早的 "+number(std::max(0,count(a.history)-a.capacityValues[0]))+
                     " 条计算和 "+number(std::max(0,count(a.drawings)-a.capacityValues[1]))+" 组绘图。":
                 p.data=="fill"?"将用当前公式填充下方已有行，并调整行号。":"执行后将更改表格中已有的数据。";
        message(a,"确认操作",what);
        a.keys({soft("确认","exec",true),soft("取消","exit")});
    } else return false;
    return true;
}

bool toolsKey(App& a,const Str& key) {
    auto& p=a.screen();
    if(key=="left" && !a.items.empty()) {a.back();return true;}
    if(p.id=="templates") {
        int extra=a.destination() && a.destination()->matrix()?4:0;
        int cols=templateColumns(a,extra!=0);
        if(arrow(key)) {
            p.choice=wrap(p.choice+dir(key)*(oneOf(key,"up down")?cols:1),count(Templates)+extra);
            return true;
        }
        if(key=="exec" || starts(key,"tplpick:")) {
            int index=key=="exec"?p.choice:indexOf(key,count(Templates)+extra-1);
            if(index<0) return true;
            a.back();
            if(index<extra) {
                int d=index<2?1:-1;
                if(auto* field=a.destination()) {
                    field->resize(index%2?0:d,index%2?d:0);
                    if(!field->error.empty()) a.say(field->error,true);
                }
            } else a.press("tpl:"+Str(Templates[index-extra].id));
            return true;
        }
        return true;
    }
    if(p.id=="matrix") {
        if(key=="up" || key=="down" || key=="next" || key=="prev") p.choice=1-p.choice;
        else if(key=="exec") {
            a.back();
            if(auto* e=a.destination()) e->insert("matrix",a.matrixRows,a.matrixCols);
        } else {
            if(starts(key,"inc:") || starts(key,"dec:")) p.choice=indexOf(key,1)==1;
            int& n=p.choice?a.matrixCols:a.matrixRows;
            if(oneOf(key,"left txt:-") || starts(key,"dec:")) n=clamp(n-1,1,12);
            else if(oneOf(key,"right txt:+") || starts(key,"inc:")) n=clamp(n+1,1,12);
            else if(starts(key,"txt:")) n=clamp(natural(key.substr(4),12,n),1,12);
        }
        return true;
    }
    if(p.id=="message") {
        if(key=="exec") a.back();
        else if(arrow(key)) p.choice=std::max(0,p.choice+dir(key));
        return true;
    }
    if(p.id=="confirm") {
        if(key=="exec") {
            Str action=p.data;a.back();
            if(action=="reset") a.reset();
            else if(action=="clearHistory") {a.history.clear();a.tape={};a.historyCursor=a.preview=-1;a.back();}
            else if(action=="capacity") a.applyCapacity(true);
            else a.tableAction(action);
        }
        return true;
    }
    if(p.id=="guide") {
        auto& guide=a.guide;
        if(key=="example") {
            auto samples=split(Tasks[guide.task].example,'|');
            for(int i=0;i<count(samples);++i) guide.fields[i].load(samples[i],true,true);
            guide.index=0;
        } else if(starts(key,"slot:")) guide.index=natural(key.substr(5),count(guide.fields)-1,0);
        else if(key=="exec") {
            if(guide.index==count(guide.fields)-1) a.finishGuide(true);
            else ++guide.index;
        } else if(key=="finish") a.finishGuide(false);
        else if(oneOf(key,"next prev up down") && guide.fields[guide.index].path.empty())
            guide.index=wrap(guide.index+dir(key),count(guide.fields));
        else return false;
        return true;
    }
    if(p.id=="keyboard" && starts(key,"deck:")) {int n=indexOf(key,2);p.choice=n>=0 && n!=p.choice?n:0;return true;}
    if(oneOf(p.id,"tasks catalog") && oneOf(key,"example blank explain")) {
        int i=actualTask(a);if(i<0) return true;
        auto& t=Tasks[i];
        if(key=="explain") a.open("message",0,0,Str(t.label)+"|"+t.hint+"\n"+taskCall(t,split(t.example,'|')));
        else {
            a.closeToField();
            if(auto* e=a.destination()) e->insertTask(t,key=="example"?split(t.example,'|'):Strings(split(t.fields,' ').size()));
        }
        return true;
    }
    if(p.id=="vars" && key=="purge") {
        auto& entry=a.items[p.choice];
        if(starts(entry.command,"variable:")) {
            Str name=entry.command.substr(9);
            a.cas.error.clear();a.cas.clear(name);p.choice=0;a.say("已清除 "+name);
        } else a.say("请先选择已保存的变量或假设",true);
        return true;
    }
    if(!a.items.empty() && (key=="left" || key=="clear")) {a.back();return true;}
    return false;
}

bool App::execute(const Str& command) {
    auto dest=destination();
    int i=indexOf(command,4096);
    if(starts(command,"option:")) openSetting(i);
    else if(starts(command,"set:")) chooseSetting(i);
    else if(command=="capacity") {
        capacityValues[0]=cas.opts.historyLimit;capacityValues[1]=cas.opts.drawingLimit;
        open("capacity");
    }
    else if(starts(command,"topic:") && i>=0 && i<count(Help)) open("message",0,0,Str(Help[i][0])+"|"+Help[i][1]);
    else if(command=="help") open("help");
    else if(command=="reset") open("confirm",0,0,"reset");
    else if(command=="drawings") {
        if(drawings.empty()) say("暂无绘图记录");
        else open("drawings");
    } else if(starts(command,"openRecord:") && i>=0 && i<count(history)) {
        historyScroll=0;open("detail",i);
    } else if(starts(command,"drawing:") && i>=0 && i<count(drawings)) {
        Drawing d=drawings[i];
        go("graph");curveCount=count(d.functions);curve=0;
        for(int j=0;j<curveCount;++j) functions[j].load(d.functions[j],false);
        graph.range=d.window;cas.opts.degree=d.degree;cas.opts.complex=d.complex;
        drawGraph(false);
    } else if(starts(command,"analysis:") && i>=0 && i<=3) {
        if(i==2) {
            if(curveCount<2) say("请先添加第二条曲线",true);
            else if(curveCount==2) analyze(Analysis::Intersection,1-curve);
            else open("intersection");
        } else analyze(Analysis(i));
    } else if(starts(command,"against:")) analyze(Analysis::Intersection,i);
    else if(command=="window") startWindow();
    else if(command=="fit") {
        if(graph.fit()) {back();drawGraph();} else say("无法自动适应范围",true);
    } else if(command=="grid") cas.opts.grid=!cas.opts.grid;
    else if(command=="table") {if(page()=="viewMenu") back();open("coordinates",traceIndex);}
    else if(starts(command,"stats:") && i>=0 && i<10) statistics(i);
    else if(starts(command,"sheet:")) {
        Str action=command.substr(6);
        if(oneOf(action,"column clear remove fill example") && !sheet.rows.empty()) open("confirm",0,0,action);
        else tableAction(action);
    } else if(starts(command,"metric:") && i>=0 && i<count(sheet.report.metrics)) open("metric",i);
    else if(!dest) return false;
    else if(command=="optn") open("groups");
    else if(command=="compact") open("keyboard");
    else if(command=="matrix" || command=="tpl:matrix" || command=="tpl:vector") {
        matrixRows=command=="tpl:vector"?1:2;matrixCols=matrixRows==1?3:2;open("matrix");
    } else if(oneOf(command,"templates vars symbols edit catalog memory constantGroups assumptions")) open(command);
    else if(starts(command,"group:") && i>=0 && i<count(Groups)) open("tasks",0,i);
    else if(starts(command,"task:") && i>=0 && i<count(Tasks)) {
        if(page()=="catalog") {closeToField();dest->insertTask(Tasks[i],Strings(split(Tasks[i].fields,' ').size()));}
        else startGuide(i);
    } else if(starts(command,"variable:")) {
        Str name=command.substr(9);auto* b=cas.state.find(name);
        closeToField();
        if(b && !b->params.empty()) dest->block(Part(name,count(b->params)),false);
        else dest->paste(name);
    } else if(starts(command,"atom:")) {closeToField();dest->insert(command.substr(5));}
    else if(starts(command,"symbol:") && i>=0 && i<count(symbols)) {
        closeToField();Str text=symbols[i];
        if(oneOf(text,"pi inf M Ans")) dest->insert(text);else dest->type(text);
    } else if(starts(command,"memory:")) {closeToField();remember(command.substr(7));}
    else if(starts(command,"assume:") && i>=0 && i<=count(Flags)) {
        closeToField();
        Str name=dest->selected();
        if(!identifier(name)) name="x";
        dest->load(i==count(Flags)?"clear("+name+")":"assume("+name+","+Flags[i]+")");
        say("可修改变量名，按 EXE 执行");
    } else if(command=="define") {
        closeToField();
        if(dest->empty()) say("请先输入函数表达式",true);
        else {dest->load("f(x):="+dest->source());say("可改写函数名，按 EXE 保存");}
    } else if(starts(command,"edit:")) {closeToField();press(command.substr(5));}
    else return false;
    return true;
}
bool editKey(App& a,Editor& e,const Str& key) {
    if(starts(key,"txt:")) {
        Str text=key.substr(4);
        if(oneOf(text,"× ÷ − π ∞")) text=normalized(text);
        e.type(text,a.physical);
    } else if(starts(key,"tpl:")) {
        Str id=key.substr(4);
        if(templateById(id) || oneOf(id,"square sin cos tan sec cot asin acos atan log10 ln exp integrate exp10 Ans M pi inf"))
            e.insert(id);
    } else if(starts(key,"resize:")) {
        int i=natural(key.substr(7),3);
        if(i>=0) {int d=i<2?1:-1;e.resize(i%2?0:d,i%2?d:0);}
    } else if(key=="power10") e.insert("power10");
    else if(key=="clear") e.clear();
    else if(key=="delete" || key=="forward") e.erase(key=="forward");
    else if(arrow(key) || oneOf(key,"prev next home end before after")) e.move(key,a.shift);
    else if(key=="selectAll") {e.path.clear();e.select();}
    else if(key=="selectSlot") e.select();
    else if(key=="copy" || key=="cut") {
        a.clip(e.selection()?e.selected():e.source());
        if(key=="cut") {if(e.selection()) e.erase();else e.clear();}
    } else if(starts(key,"paste:")) e.paste(key.substr(6));
    else if(key=="paste") {if(!a.clipboard.empty()) e.paste(a.clipboard);else a.say("剪贴板为空");}
    else if(key=="undo" || key=="redo") e.undo(key=="redo");
    else return false;
    return true;
}
} // namespace arc
