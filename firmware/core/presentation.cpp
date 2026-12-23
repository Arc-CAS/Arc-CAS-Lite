#include "display.hpp"

namespace arc {
namespace {
// The engine distinguishes user's identifiers (arcv...) from the integer
// parameters and integration constants it creates itself. Keep that distinction
// until after allocating local labels, even when the visible spellings collide.
bool parameter(const Str& token) {
    if(token.size()<3 || (token[0]!='n' && token[0]!='c') || token[1]!='_') return false;
    return std::all_of(token.begin()+2,token.end(),digit);
}
template<class Visit> void identifiers(const Str& s,Visit visit) {
    for(int i=0;i<count(s);) {
        if(!alpha(s[i])) {++i;continue;}
        int start=i++;
        while(word(s[i])) ++i;
        visit(start,i,s.substr(start,i-start));
    }
}
Str localized(const Str& raw) {
    Strings reserved,keys,aliases;
    identifiers(raw,[&](int,int,const Str& token) {
        if(starts(token,"arcv") && parameter(token.substr(4))) reserved.push_back(token.substr(4));
    });
    Str out;
    int next[2]={},start=0;
    identifiers(raw,[&](int from,int end,const Str& token) {
        if(!parameter(token)) return;
        int slot=int(std::find(keys.begin(),keys.end(),token)-keys.begin());
        if(slot==count(keys)) {
            Str alias;
            do {alias=token.substr(0,2)+number(next[token.front()=='c']++);}
            while(std::find(reserved.begin(),reserved.end(),alias)!=reserved.end());
            keys.push_back(token);
            aliases.push_back(std::move(alias));
        }
        out.append(raw,start,from-start);out+=aliases[slot];start=end;
    });
    out.append(raw,start,Str::npos);
    return visible(out);
}

// Logical infix operators are not part of the calculator's input grammar.
// Preserve Giac's grouping and do not let implicit multiplication consume them.
Row conditions(const Str& text,int depth=0) {
    if(depth>MaxDepth) return readMath(text,true);
    if(text.size()>=2 && (text.front()=='(' || text.front()=='[')) {
        int level=0,stop=0;
        for(char c:text) {
            ++stop;
            if(c=='(' || c=='[') ++level;
            if((c==')' || c==']') && --level==0) break;
        }
        if(!level && stop==count(text)) {
            Str inner=text.substr(1,text.size()-2);
            if(text.front()=='(') {
                Part group("group",1);
                group.slots[0]=conditions(inner,depth+1);
                return {std::move(group)};
            }
            Part vector("matrix");
            for(auto& term:split(inner,',',true)) vector.slots.push_back(conditions(trim(term),depth+1));
            vector.cols=count(vector.slots);
            return {std::move(vector)};
        }
    }
    int level=0;
    for(int i=0;i<count(text);++i) {
        if(text[i]=='(' || text[i]=='[') ++level;
        if(text[i]==')' || text[i]==']') --level;
        if(level || text[i]!=' ') continue;
        int len=text.compare(i,5," and ")==0?5:text.compare(i,4," or ")==0?4:0;
        if(len) {
            Row a=conditions(trim(text.substr(0,i)),depth+1);
            a.emplace_back(len==5?"∧":"∨");
            auto b=conditions(trim(text.substr(i+len)),depth+1);
            a.insert(a.end(),std::make_move_iterator(b.begin()),std::make_move_iterator(b.end()));
            return a;
        }
    }
    if(has(text," and ") || has(text," or ")) return readMath(text,true);
    return readMath(text);
}
void resultConventions(Row& row) {
    for(auto& p:row) {
        // Giac prints condition first. The template expects expression first.
        if(p.text=="piecewise" && p.slots.size()==3) std::swap(p.slots[0],p.slots[1]);
        for(auto& child:p.slots) resultConventions(child);
    }
}
}

int constantBase(const Constant& value) {
    Str symbol=value.symbol;
    if(std::strcmp(value.key,"atm")==0) return count(symbol);
    int split=0;
    rune(symbol,split);
    return split;
}
Str displayValue(const Value& v,bool approximate) {
    Str text=v.show(approximate);
    if((has(text,"n_") || has(text,"c_")) && !v.raw.empty() && visible(v.raw)==text)
        return localized(v.raw);
    return text;
}
Row resultRow(const Value& v,bool approximate) {
    Str text=displayValue(v,approximate);
    Row result=has(text," and ") || has(text," or ")?conditions(text):readMath(text);
    if(has(text,"piecewise(")) resultConventions(result);
    return result;
}

// Short single-line previews (history list, variable list and graph legend).
// Fractions remain explicit here: removing a star after '/' can change the
// perceived denominator. The two-dimensional compositor owns full formulas.
Str mathSummary(const Str& s) {
    constexpr const char* subscripts[]={"₀","₁","₂","₃","₄","₅","₆","₇","₈","₉"};
    Str label;
    bool quotient=has(s,"/");
    for(int i=0;i<count(s);) {
        if(alpha(s[i])) {
            int from=i++;
            while(word(s[i])) ++i;
            Str name=s.substr(from,i-from);
            auto under=name.find('_');
            if(name=="pi") label+="π";
            else if(name=="inf" || name=="infinity") label+="∞";
            else if(under!=Str::npos && under+1<name.size() &&
                std::all_of(name.begin()+under+1,name.end(),digit)) {
                label+=name.substr(0,under);
                for(size_t j=under+1;j<name.size();++j) label+=subscripts[name[j]-'0'];
            } else label+=name;
        } else if(s[i]=='*') {
            char left=i?s[i-1]:0,right=s[i+1];
            int start=i;
            while(start>0 && (digit(s[start-1]) || s[start-1]=='.')) --start;
            bool coefficient=digit(left) && (!start || (!word(s[start-1]) && s[start-1]!='^'));
            bool suffix=alpha(right) || right=='(';
            bool pi=s.compare(i+1,2,"pi")==0 && !word(s[i+3]);
            if(left=='.') label+="*";
            else if(!quotient && suffix && right!='e' && right!='E' && (coefficient || left==')' || pi)) {
                if(left==')') label+=" ";
            } else label+=(digit(left) && digit(right))?"×":"·";
            ++i;
        } else label+=s[i++];
    }
    return label;
}
} // namespace arc
