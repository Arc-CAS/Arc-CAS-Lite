#include "editor.hpp"

namespace arc {
const Template* templateById(const Str& id) {
    for(auto& t:Templates) if(t.id==id) return &t;
    return nullptr;
}
namespace {
Row plain(const Str& s) {
    Row row;
    for(int i=0;i<count(s);) {
        int begin=i;
        rune(s,i);
        row.emplace_back(s.substr(begin,i-begin));
    }
    return row;
}
void append(Row& a,Row b) {
    a.insert(a.end(),std::make_move_iterator(b.begin()),std::make_move_iterator(b.end()));
}
int precedence(const Expr& e) {
    if(e.kind!=Expr::Binary) return e.kind==Expr::Unary && (e.name=="-" || e.name=="+")?50:100;
    return e.name==":="?1:oneOf(e.name,"= < > >= <= !=")?10:oneOf(e.name,"+ -")?20:
           oneOf(e.name,"^ .^")?60:30;
}
struct Reader {
    const Vec<Expr>& nodes;
    bool valid=true;
    Row convert(int id,int min=0,int depth=0) {
        if(depth>MaxDepth) {valid=false;return {};}
        auto& e=nodes[id];
        auto& k=e.name;
        int p=precedence(e);
        auto child=[&](int i,int minimum=0){return convert(e.args[i],minimum,depth+1);};
        Row result;
        if(e.kind==Expr::Number || e.kind==Expr::Name) {
            if(oneOf(k,"pi inf Ans")) result.emplace_back(k);
            else return plain(k);
        } else if(e.kind==Expr::Call && k=="phys" && e.args.size()==1 && constant(nodes[e.args[0]].name)) {
            result.emplace_back("phys("+nodes[e.args[0]].name+")");
        } else if(e.kind==Expr::Binary) {
            if(k=="^" || k=="/") {
                Part a(k=="^"?"power":"frac",2);
                a.slots[0]=child(0,k=="^"?61:0); a.slots[1]=child(1);
                result.push_back(std::move(a));
                if(k=="/") p=100;
            } else {
                result=child(0,p);
                append(result,plain(k));
                append(result,child(1,p+1));
            }
        } else if(e.kind==Expr::Unary) {
            if(k=="!" || k=="'") {result=child(0,70);result.emplace_back(k);}
            else {result.emplace_back(k);append(result,child(0,p));}
        } else if(e.kind==Expr::Vector) {
            int width=count(e.args);
            if(!width || width>MaxMatrix) {valid=false;return {};}
            bool two=nodes[e.args[0]].kind==Expr::Vector;
            if(two) width=count(nodes[e.args[0]].args);
            if(width<1 || width>MaxMatrix) {valid=false;return {};}
            Part a("matrix"); a.cols=width;
            for(int item:e.args) {
                if(!two) a.slots.push_back(convert(item,0,depth+1));
                else {
                    if(nodes[item].kind!=Expr::Vector || count(nodes[item].args)!=width) {valid=false;return {};}
                    for(int cell:nodes[item].args) a.slots.push_back(convert(cell,0,depth+1));
                }
            }
            result.push_back(std::move(a));
        } else {
            if(e.args.empty() || oneOf(k,"power group index mixed matrix system")) {valid=false;return {};}
            Part a(k); a.typed=true;
            for(int item:e.args) a.slots.push_back(convert(item,0,depth+1));
            result.push_back(std::move(a));
        }
        if(p<min) {
            Part group("group",1); group.slots.front()=std::move(result);
            return {std::move(group)};
        }
        return result;
    }
};
bool simple(const Str& s) {
    if(s.empty()) return false;
    for(auto c:s) if(!word(c) && c!='.') return false;
    return true;
}
bool grouped(const Str& s) {
    if(s.size()<2 || s.front()!='(' || s.back()!=')') return false;
    int level=0;
    for(int i=0;i<count(s)-1;++i) {
        if(s[i]=='(') ++level;
        if(s[i]==')' && --level==0) return false;
    }
    return level==1;
}
bool atomic(const Str& s) {
    if(simple(s) || s=="□" || grouped(s)) return true;
    int i=0;
    while(i<count(s) && word(s[i])) ++i;
    return i>0 && i<count(s) && alpha(s.front()) && grouped(s.substr(i));
}
Str wrapArg(const Str& s) {return atomic(s)?s:"("+s+")";}
Str piece(const Part& p,bool draft) {
    Str k=p.text;
    if(p.slots.empty()) return k;
    Strings a;
    for(auto& child:p.slots) a.push_back(writeMath(child,draft));
    if(!draft && !p.typed) {
        if(k=="integrate" && a.size()==4 && a[2].empty() && a[3].empty()) a.resize(2);
        if(k=="diff" && a.size()==3 && a[2].empty()) a.pop_back();
        if(k=="root" && a.size()==2 && a[1].empty()) { k="sqrt"; a.pop_back(); }
        if(k=="mixed" && a.size()==3 && a[0].empty()) { k="frac"; a.erase(a.begin()); }
    }
    if(draft) for(auto& arg:a) if(arg.empty()) arg="□";
    if(k=="group") return "("+a[0]+")";
    if(k=="power" && a.size()==2) {
        Str base=a[0];
        if(!atomic(base)) base="("+base+")";
        return base+"^"+wrapArg(a[1]);
    }
    if(k=="frac" && a.size()==2) return wrapArg(a[0])+"/"+wrapArg(a[1]);
    if(k=="mixed" && a.size()==3) return "("+a[0]+"+"+wrapArg(a[1])+"/"+wrapArg(a[2])+")";
    if(k=="index" && a.size()==2) return a[0]+"_"+a[1];
    if(k=="system" && a.size()==4) return "solve(["+a[0]+","+a[1]+"],["+a[2]+","+a[3]+"])";
    if(k=="matrix" && p.cols>0) {
        Str text="[";
        for(int i=0;i<count(a);++i) {
            if(i) text+=i%p.cols?",":";";
            text+=a[i];
        }
        return text+"]";
    }
    return k+"("+join(a)+")";
}
}
Row readMath(const Str& s,bool linear) {
    Str text=normalized(s);
    if(!linear && !text.empty() && count(text)<=MaxInput) {
        Syntax tree;
        if(tree.parse(text)) {
            Reader reader{tree.nodes};
            Row out=reader.convert(tree.root);
            if(reader.valid && count(writeMath(out))<=MaxInput) return out;
        }
    }
    return plain(text);
}
Str writeMath(const Row& row,bool draft) {
    Str out;
    bool wasAtom=false;
    for(auto& p:row) {
        Str s=piece(p,draft);
        bool atom=!p.slots.empty() || starts(s,"phys(") || oneOf(s,"pi Ans inf");
        if(!out.empty() && !s.empty() && (wasAtom || atom) &&
            (word(out.back()) || out.back()==')' || out.back()==']') &&
            (word(s.front()) || s.front()=='(' || s.front()=='[')) out+="*";
        out+=s;
        wasAtom=atom;
    }
    return out;
}
} // namespace arc
