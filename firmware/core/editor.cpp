#include "editor.hpp"

namespace arc {
namespace {
// Compact undo/restore format: ASCII input is stored as-is. Template records
// carry only names and slot boundaries, never object addresses.
constexpr char Open=1, Slot=2, Close=3, Atom=4;
void encode(const Row& row,Str& out) {
    for(auto& p:row) {
        if(p.slots.empty()) {
            if(p.text.size()==1) out+=p.text;
            else {out+=Atom;out+=p.text;out+=Close;}
            continue;
        }
        out+=Open; out+=char(32+p.cols);out+=char('0'+p.typed+2*p.preset);out+=p.text;
        for(auto& slot:p.slots) {out+=Slot;encode(slot,out);}
        out+=Close;
    }
}
bool decode(Row& row,const Str& wire,int& i,int depth=0) {
    if(depth>MaxDepth) return false;
    while(i<count(wire) && wire[i]!=Slot && wire[i]!=Close) {
        char c=wire[i++];
        if(c==Open || c==Atom) {
            Part p;
            if(c==Open) {
                if(i+2>=count(wire)) return false;
                p.cols=wire[i++]-32;
                int flags=wire[i++]-'0';
                if(p.cols<0 || p.cols>MaxMatrix || flags<0 || flags>3) return false;
                p.typed=flags&1;p.preset=flags&2;
            }
            int base=i;
            while(i<count(wire) && wire[i]!=Slot && wire[i]!=Close) ++i;
            if(i==base || i-base>48 || i==count(wire)) return false;
            p.text=wire.substr(base,i-base);
            while(i<count(wire) && wire[i]==Slot) {
                if(c!=Open || count(p.slots)>=144) return false;
                ++i;
                p.slots.emplace_back();
                if(!decode(p.slots.back(),wire,i,depth+1)) return false;
            }
            if(i>=count(wire) || wire[i++]!=Close || (c==Open && p.slots.empty())) return false;
            if(p.cols && (p.text!="matrix" || count(p.slots)%p.cols || count(p.slots)>12*p.cols)) return false;
            if(c==Open && ((p.text=="matrix" && !p.cols) || (p.text!="matrix" && p.slots.size()>32))) return false;
            row.push_back(std::move(p));
        } else {
            if(c<32 || c>126) return false;
            row.emplace_back(Str(1,c));
        }
    }
    return true;
}
bool optional(const Part& p,int slot) {
    if(p.typed) return false;
    auto& a=p.slots;
    return (p.text=="integrate" && a.size()==4 && slot>=2 && a[2].empty() && a[3].empty()) ||
           (p.text=="mixed" && slot==0) || (p.text=="root" && slot==1) || (p.text=="diff" && slot==2);
}
bool findMissing(const Row& row,Path& path) {
    for(int i=0;i<count(row);++i) {
        auto& p=row[i];
        for(int j=0;j<count(p.slots);++j) {
            path.push_back(i);path.push_back(j);
            if((p.slots[j].empty() && !optional(p,j)) || findMissing(p.slots[j],path)) return true;
            path.resize(path.size()-2);
        }
    }
    return false;
}
int direction(const Str& s) {return oneOf(s,"left up prev before")?-1:1;}
void push(Vec<EditState>& stack,EditState item) {
    size_t bytes=item.wire.size();
    for(auto& s:stack) bytes+=s.wire.size();
    while(!stack.empty() && (stack.size()>=60 || bytes>65536)) {
        bytes-=stack.front().wire.size(); stack.erase(stack.begin());
    }
    stack.push_back(std::move(item));
}
}
const Row& Editor::current()const {
    const Row* target=&row;
    for(int i=0;i<count(path);i+=2) target=&(*target)[path[i]].slots[path[i+1]];
    return *target;
}
Row& Editor::current(){return const_cast<Row&>(std::as_const(*this).current());}
const Part* Editor::parent(int up)const {
    const Row* target=&row;
    for(int i=0;i<count(path);i+=2) {
        auto& p=(*target)[path[i]];
        if(i==count(path)-2-up*2) return &p;
        target=&p.slots[path[i+1]];
    }
    return nullptr;
}
bool Editor::valid(const Cursor& cur)const {
    const Row* target=&row;
    if(cur.path.size()%2 || cur.path.size()>2*MaxDepth) return false;
    for(int i=0;i<count(cur.path);i+=2) {
        int n=cur.path[i], slot=cur.path[i+1];
        if(n<0 || n>=count(*target) || slot<0 || slot>=count((*target)[n].slots)) return false;
        target=&(*target)[n].slots[slot];
    }
    return cur.pos>=0 && cur.pos<=count(*target);
}
Str Editor::source(bool draft)const {return writeMath(row,draft);}
Str Editor::selected()const {
    if(!selection()) return {};
    auto& seq=current();
    return writeMath(Row(seq.begin()+std::min(pos,anchor),seq.begin()+std::max(pos,anchor)));
}
Str Editor::label()const {
    const Part* p=parent();
    if(!p) return linear?"单行输入":"自然书写";
    int slot=path.back();
    if(p->cols) return "矩阵  "+number(slot/p->cols+1)+" 行 "+number(slot%p->cols+1)+" 列";
    if(p->text=="frac") return slot?"分母":"分子";
    if(p->text=="power") return slot?"指数":"底数";
    if(p->text=="mixed") return slot==0?"整数部分":slot==1?"分子":"分母";
    if(p->text=="group") return "括号内";
    if(p->text=="index") return slot?"下标":"变量";
    for(auto& t:Tasks) if(p->text==t.name) {
        auto fields=split(t.fields,' ');
        if(fields.size()==p->slots.size()) return Str(t.label)+" · "+fields[slot];
    }
    return "参数 "+number(slot+1)+" / "+number(count(p->slots));
}
Str Editor::submit() {
    error.clear();
    Path missing;
    if(findMissing(row,missing)) {
        path=std::move(missing);pos=0;anchor=-1; error="请填写"+label();return {};
    }
    Str text=trim(source(false));
    if(text.empty()) error="请先输入算式";
    if(count(text)>MaxInput) error="算式太长，请拆分输入";
    return error.empty()?text:Str();
}
EditState Editor::snapshot()const {
    EditState s;
    encode(row,s.wire);
    s.path=path;s.pos=pos;s.anchor=anchor;s.linear=linear;
    return s;
}
bool Editor::restore(const EditState& s) {
    if(s.wire.size()>MaxInput*3) return false;
    Row parsed;int i=0;
    if(!decode(parsed,s.wire,i) || i!=count(s.wire)) return false;
    auto old=std::move(row);
    row=std::move(parsed);
    if(!valid(s)) {row=std::move(old);return false;}
    path=s.path;pos=s.pos;linear=s.linear;
    anchor=s.anchor<0 || s.anchor>count(current())?-1:s.anchor;
    return true;
}
void Editor::save() { push(before,snapshot());after.clear();error.clear(); }
void Editor::undo(bool redo) {
    auto& stack=redo?after:before;
    if(stack.empty()) {error=redo?"没有可重做的操作":"没有可撤销的操作";return;}
    push(redo?before:after,snapshot());
    restore(stack.back());stack.pop_back();error.clear();
}
void Editor::load(const Str& text,bool record,bool highlight) {
    if(count(text)>MaxInput) {error="输入太长";return;}
    if(record) save(); else {before.clear();after.clear();}
    row=readMath(text,linear);path.clear();pos=count(row);anchor=highlight?0:-1;error.clear();
}
void Editor::clear(bool record){load("",record);}
void Editor::switchMode(bool singleLine) {
    if(singleLine==linear) return;
    Str s=source();
    if(has(s,"□")) {error="请先填好空框再切换";return;}
    linear=singleLine;
    load(s,false);
}
void Editor::select() {anchor=0;pos=count(current());}
void Editor::locate(const Cursor& cursor,bool extend) {
    if(!valid(cursor)) return;
    if(extend && path==cursor.path) {if(anchor<0) anchor=pos;}
    else anchor=-1;
    path=cursor.path; pos=cursor.pos;
}
void Editor::dropSelection() {
    if(selection()) {
        auto& seq=current(); int start=std::min(pos,anchor),end=std::max(pos,anchor);
        seq.erase(seq.begin()+start,seq.begin()+end);
        pos=start;
    }
    anchor=-1;
}
void Editor::splice(const Row& items) {
    dropSelection();
    auto& seq=current();
    seq.insert(seq.begin()+pos,items.begin(),items.end());
    pos+=count(items);
}
void Editor::paste(const Str& text) {
    Str s=normalized(text);
    if(count(s)+count(source())-count(selected())>MaxInput) { error="输入太长，请分段粘贴";return; }
    for(char& c:s) if(space(c)) c=' '; else if(static_cast<unsigned char>(c)<32) {error="含无效控制字符";return;}
    if(s.empty()) return;
    save();
    splice(readMath(s,linear));
}
int Editor::operandStart()const {
    auto& seq=current();
    if(pos<1) return pos;
    int start=pos-1;
    while(start>0 && oneOf(seq[start].text,"! '")) --start;
    auto& p=seq[start];
    if(!p.slots.empty() || p.text.size()!=1) return start;
    if(!word(p.text[0]) && p.text!=".") return pos;
    // Find the final typed operand, keeping all digits of an identifier
    // together. A numeric coefficient before the name stays outside the slot.
    int end=start+1;
    auto at=[&](int i)->char {
        return i>=0 && i<end && seq[i].text.size()==1?seq[i].text[0]:0;
    };
    while(start>0 && (word(at(start-1)) || at(start-1)=='.' ||
          ((at(start-1)=='-' || at(start-1)=='+') && (at(start-2)=='e' || at(start-2)=='E'))))
        --start;
    for(int i=start;i<end;) {
        start=i;
        char c=at(i++);
        if(alpha(c)) {
            while(word(at(i))) ++i;
        } else if(digit(c) || c=='.') {
            while(digit(at(i)) || at(i)=='.') ++i;
            if(at(i)=='e' || at(i)=='E') {
                int exponent=i+1;
                if(at(exponent)=='+' || at(exponent)=='-') ++exponent;
                if(digit(at(exponent))) {
                    i=exponent;
                    while(digit(at(i))) ++i;
                }
            }
        }
    }
    return start;
}
bool Editor::move(const Str& key,bool extend) {
    int step=direction(key), len=count(current());
    bool horizontal=key=="left" || key=="right";
    if(extend && (horizontal || key=="home" || key=="end")) {
        if(anchor<0) anchor=pos;
        pos=key=="home"?0:key=="end"?len:clamp(pos+step,0,len);
        return true;
    }
    if(selection() && horizontal) {
        pos=step<0?std::min(anchor,pos):std::max(anchor,pos);anchor=-1;return true;
    }
    anchor=-1;
    if(key=="home" || key=="end") {pos=key=="home"?0:len;return true;}
    if(key=="before" || key=="after") {
        if(path.empty()) pos=step<0?0:len;
        else {pos=path[path.size()-2]+(step>0);path.resize(path.size()-2);}
        return true;
    }
    if(horizontal && (step<0?pos>0:pos<len)) {
        int target=pos-(step<0);
        auto& p=current()[target];
        if(p.slots.empty()) pos+=step;
        else {
            path.push_back(target);path.push_back(step<0?count(p.slots)-1:0);
            pos=step<0?count(current()):0;
        }
        return true;
    }
    if(path.empty()) {
        if(linear && (key=="next" || key=="prev")) {
            for(int i=pos-(step<0);i>=0 && i<len;i+=step) {
                if(oneOf(current()[i].text,", ;")) {pos=i+(step>0);return true;}
                if(step>0 && oneOf(current()[i].text,") ]")) {pos=i+1;return true;}
                if(step<0 && oneOf(current()[i].text,"( [")) {pos=i;return true;}
            }
        }
        if(key=="next" || key=="prev") {
            for(int i=pos-(step<0);i>=0 && i<len;i+=step) if(!current()[i].slots.empty()) {
                pos=i+(step<0);return move(step<0?"left":"right");
            }
        }
        return false;
    }
    auto& p=*parent();
    int slot=path.back(),next=slot+step;
    bool vertical=key=="up" || key=="down";
    if(vertical) {
        if(p.cols) next=slot+step*p.cols;
        else if(oneOf(p.text,"power root")) next=slot-step;
        else if(p.text=="integrate" || p.text=="prod" || p.text=="sum") next=step>0?2:3;
        if(next<0 || next>=count(p.slots) || next==slot) return false;
    }
    if(next>=0 && next<count(p.slots)) {
        path.back()=next;
        pos=vertical?std::min(pos,count(current())):step>0?0:count(current());
    } else move(step<0?"before":"after");
    return true;
}

bool Editor::erase(bool forward) {
    auto& seq=current();
    if(selection()) {save();dropSelection();return true;}
    int index=pos-(forward?0:1);
    if(index>=0 && index<count(seq)) {
        if(!seq[index].slots.empty()) return move(forward?"right":"left");
        save();seq.erase(seq.begin()+index);pos=index;anchor=-1;return true;
    }
    if(path.empty()) return false;
    auto& p=*parent();
    int slot=path.back();
    bool unwrap=(seq.empty() && (slot==0 || oneOf(p.text,"frac power index"))) ||
                (p.text=="group" && !forward && pos==0);
    if(!unwrap) return move(forward?"right":"left");
    save();
    int old=path[path.size()-2];
    Row keep=p.slots[0];
    if(slot==0 && p.slots.size()>1 && !p.preset && p.text=="frac") keep=p.slots[1];
    if(slot==0 && seq.empty() && p.text!="frac" && !p.preset) {
        for(auto& item:p.slots) if(!item.empty()) {keep=item;break;}
    }
    path.resize(path.size()-2);
    auto& outer=current();
    outer.erase(outer.begin()+old);
    pos=old;
    splice(keep);
    return true;
}

void Editor::block(Part p,bool wrap) {
    if(path.size()>=2*MaxDepth || count(source())>MaxInput-64) {error="输入空间不足";return;}
    save();
    bool had=selection();
    int start=had?std::min(pos,anchor):wrap?operandStart():pos;
    int end=had?std::max(pos,anchor):pos;
    auto& seq=current();
    if(wrap && !p.slots.empty() && start<end && p.slots[0].empty())
        p.slots[0]=Row(seq.begin()+start,seq.begin()+end);
    seq.erase(seq.begin()+start,seq.begin()+end);
    anchor=-1;pos=start;
    if(linear && !p.slots.empty()) {
        Str s=writeMath({p});
        if(p.text=="frac") s="frac("+writeMath(p.slots[0])+(p.slots[0].empty()?"□":"")+",□)";
        size_t blank=s.find("□");
        int distance=blank==Str::npos?0:count(readMath(s.substr(0,blank),true));
        replaceAll(s,"□","");
        splice(readMath(s,true));
        if(blank!=Str::npos) pos=start+distance;
        return;
    }
    seq.insert(seq.begin()+pos,std::move(p));
    auto& inserted=seq[pos];
    int target=-1;
    for(int j=0;j<count(inserted.slots);++j) if(inserted.slots[j].empty()) {target=j;break;}
    if(target>=0) {path.push_back(pos);path.push_back(target);pos=0;}
    else ++pos;
}
void Editor::insert(const Str& id,int rows,int cols,bool physical) {
    if(oneOf(id,"Ans M pi inf") || starts(id,"phys(")) {
        if(linear) paste(id);else block(Part(id),false);
        return;
    }
    auto t=templateById(id);
    Part p(t?t->code:id,t?t->slots:1);
    p.typed=physical;
    if(id=="matrix" || id=="vector") {
        rows=rows?rows:id=="vector"?1:2; cols=cols?cols:id=="vector"?3:2;
        if(rows<1 || rows>12 || cols<1 || cols>12) {error="矩阵尺寸范围为 1–12";return;}
        p=Part("matrix",rows*cols);p.cols=cols;
    }
    if(oneOf(id,"square cube inverse")) {
        p=Part("power",2);p.slots[1]=readMath(id=="square"?"2":id=="cube"?"3":"-1");p.preset=true;
    }
    if(id=="integrate") p=Part("integrate",2);
    if(id=="log10") {p=Part("log",2);p.slots[1]=readMath("10");p.preset=true;}
    if(id=="power10" || id=="exp10") {
        if(id=="exp10") type("*");
        p=Part("power",2);p.slots[0]=readMath("10");
    }
    bool take=oneOf(p.text,"frac power index factorial") || selection();
    block(std::move(p),take);
}
void Editor::insertTask(const Task& task,const Strings& args) {
    Part p(task.name);
    for(auto& arg:args) p.slots.push_back(readMath(arg));
    block(std::move(p),true);
}
void Editor::type(const Str& input,bool physical) {
    Str text=normalized(input);
    if(text.empty()) return;
    if(linear && text==")" && !selection() && pos<count(current()) && current()[pos].text==")") {++pos;return;}
    if(count(source())-count(selected())+count(text)>MaxInput) {error="输入达到上限";return;}
    if(!linear) {
        // A typed slash or caret ends before a function separator or closing
        // parenthesis. A dedicated fraction/power template stays explicit.
        if(!selection() && pos>0 && oneOf(text,"+ - * / = < > , := ) ] ;")) {
            while(parent() && parent()->typed && oneOf(parent()->text,"frac power") &&
                  path.back()==1 && pos==count(current()) && pos>0) move("after");
        }
        if(text=="(" || text==")") {
            if(text==")" && !selection() && parent()) {move("after");return;}
            if(!selection() && !current().empty() && ((text==")" && pos>0) || (text=="(" && !pos))) {
                int from=pos,to=pos;
                if(text==")") while(from>0 && current()[from-1].text!="=") --from;
                else while(to<count(current()) && current()[to].text!="=") ++to;
                pos=to;anchor=from;
            }
            if(text=="(" && !selection() && pos>0 && current()[pos-1].text.size()==1 && alpha(current()[pos-1].text[0])) {
                int start=operandStart();
                Str name=writeMath(Row(current().begin()+start,current().begin()+pos));
                if(name.size()>1 || oneOf(name,"f g h y u v F")) {
                    anchor=start; Part fn(name,1);fn.typed=true;block(std::move(fn),false);return;
                }
            }
            block(Part("group",1),selection());return;
        }
        if(text=="," && parent() && parent()->typed && !oneOf(parent()->text,"frac power")) {
            int index=path.back();
            if(count(parent()->slots)>=32) {error="参数太多";return;}
            save();
            auto& args=const_cast<Part*>(parent())->slots;
            Row newSlot(args[index].begin()+pos,args[index].end());
            args[index].resize(pos);
            args.insert(args.begin()+index+1,std::move(newSlot));
            path.back()++;pos=0;anchor=-1;return;
        }
        if(text=="^" || text=="/") {insert(text=="^"?"power":"frac",0,0,physical || text=="/");return;}
        if(input=="²" || input=="³") {insert(input=="²"?"square":"cube");return;}
    }
    save();splice(readMath(text,true));
}
bool Editor::matrix()const {
    for(int i=0;i<count(path)/2;++i) if(parent(i)->cols) return true;
    return false;
}
void Editor::resize(int dr,int dc) {
    int up=0;
    while(parent(up) && !parent(up)->cols) ++up;
    if(!parent(up)) {error="光标不在矩阵内";return;}
    auto& p=*const_cast<Part*>(parent(up));
    int old=p.cols,cols=old+dc,rows=count(p.slots)/old+dr;
    if(cols<1 || rows<1 || cols>12 || rows>12) {error="行列范围为 1–12";return;}
    save();
    Vec<Row> cells(rows*cols);
    for(int i=0;i<count(p.slots);++i) if(i/old<rows && i%old<cols)
        cells[(i/old)*cols+i%old]=std::move(p.slots[i]);
    p.slots=std::move(cells);p.cols=cols;
    path.resize(path.size()-2*up);
    int slot=path.back();
    path.back()=clamp(slot/old,0,rows-1)*cols+clamp(slot%old,0,cols-1);
    pos=std::min(pos,count(current()));anchor=-1;
}
} // namespace arc
