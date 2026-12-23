#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace arc {
using Str = std::string;
template<class T> using Vec = std::vector<T>;
using Strings = Vec<Str>;
constexpr char Version[] = "0.0.7";
constexpr int Protocol = 1;
constexpr int MaxInput = 4096, MaxValue = 8192, MaxRows = 160, MaxCells = 56000;
constexpr int MaxDepth = 32, MaxNodes = 1024, MaxMatrix = 12, MaxSeries = 10000;
constexpr int MaxRequest = 65536;
inline int count(const Str& s) { return static_cast<int>(s.size()); }
template<class T> int count(const Vec<T>& v) { return static_cast<int>(v.size()); }
template<class T, size_t N> constexpr int count(const T(&)[N]) { return N; }
inline int wrap(int i, int n) { return n<=0 ? 0 : (i%n+n)%n; }
inline int clamp(int i, int lo, int hi) { return std::max(lo,std::min(hi,i)); }
inline bool digit(char c) { return c>='0' && c<='9'; }
inline bool alpha(char c) { return (c>='a' && c<='z') || (c>='A' && c<='Z'); }
inline bool word(char c) { return alpha(c) || digit(c) || c=='_'; }
inline bool space(char c) { return c==' ' || c=='\n' || c=='\t' || c=='\r'; }
inline bool starts(const Str& s,const Str& prefix) { return s.compare(0,prefix.size(),prefix)==0; }
inline bool has(const Str& s, const Str& part) { return s.find(part)!=Str::npos; }
inline Str number(int n) { char b[24]; std::snprintf(b,sizeof b,"%d",n); return b; }
inline Str decimal(double x,int digits=12) {
    char b[64];
    std::snprintf(b,sizeof b,"%.*g",clamp(digits,1,17),x==0?0.0:x);
    return b;
}
inline bool real(const Str& s,double& x) {
    if(s.empty()) return false;
    char* stop=nullptr;
    x=std::strtod(s.c_str(),&stop);
    return stop==s.c_str()+s.size() && std::isfinite(x);
}
inline int natural(const Str& s,int high,int fallback=-1) {
    if(s.empty()) return fallback;
    int n=0;
    for(char c:s) {
        if(!digit(c) || n>high/10) return fallback;
        n=n*10+(c-'0');
        if(n>high) return fallback;
    }
    return n;
}
inline Str trim(const Str& s) {
    int a=0,b=count(s);
    while(a<b && space(s[a])) ++a;
    while(b>a && space(s[b-1])) --b;
    return s.substr(a,b-a);
}
inline void replaceAll(Str& s,const Str& from,const Str& to) {
    for(size_t i=0; (i=s.find(from,i))!=Str::npos; i+=to.size()) s.replace(i,from.size(),to);
}
inline Str join(const Strings& v,const Str& sep=",") {
    Str out;
    for(int i=0;i<count(v);++i) { if(i) out+=sep; out+=v[i]; }
    return out;
}
inline Strings split(const Str& s,char delimiter,bool nested=false) {
    Strings out;
    int level=0, start=0;
    for(int i=0;i<count(s);++i) {
        if(nested && (s[i]=='(' || s[i]=='[' || s[i]=='{')) ++level;
        if(nested && (s[i]==')' || s[i]==']' || s[i]=='}')) --level;
        if(level==0 && s[i]==delimiter) {
            out.push_back(s.substr(start,i-start));
            start=i+1;
        }
    }
    out.push_back(s.substr(start));
    return out;
}
inline bool oneOf(const Str& s,const char* names) {
    if(s.empty() || has(s," ")) return false;
    std::string_view options(names);
    while(!options.empty()) {
        auto sep=options.find(' ');
        if(options.substr(0,sep)==s) return true;
        if(sep==std::string_view::npos) break;
        options.remove_prefix(sep+1);
    }
    return false;
}
inline Str list(const Strings& items) { return "["+join(items)+"]"; }
inline Strings unlist(const Str& s) {
    if(s.size()<3 || s.front()!='[' || s.back()!=']') return {};
    return split(s.substr(1,s.size()-2),',',true);
}
inline int rune(const Str& s,int& i) {
    if(i<0 || i>=count(s)) return 0;
    int ch=static_cast<unsigned char>(s[i++]);
    if(ch<128) return ch;
    int n=ch>=240?3:ch>=224?2:1;
    int value=ch&(127>>(n+1));
    while(n--) {
        if(i>=count(s) || (s[i]&192)!=128) return 0xfffd;
        value=(value<<6)|(s[i++]&63);
    }
    return value;
}
inline Str normalized(Str s) {
    static const char* const table[][2] = {
        {"π","pi"},{"×","*"},{"·","*"},{"÷","/"},{"−","-"},{"–","-"},{"＋","+"},
        {"（","("},{"）",")"},{"，",","},{"；",";"},{"＝","="},{"：",":"},{"∞","inf"},
        {"≤","<="},{"≥",">="},{"≠","!="},{"′","'"},{"″","''"},{"²","^2"},{"³","^3"},
        {"√","sqrt "},{"ⅈ","i"},{"≔",":="},{" "," "},{" "," "}
    };
    for(auto& p:table) replaceAll(s,p[0],p[1]);
    return s;
}

struct Task { int group; const char *name,*label,*hint,*fields,*example; };
inline constexpr Task Tasks[]={
#include "../data/tasks.inc"
};
struct Constant { int group; const char *key,*symbol,*label,*source,*unit; };
inline constexpr Constant Constants[]={
#include "../data/constants.inc"
};
inline constexpr const char* Groups[]={"代数与化简","解方程","微积分","矩阵与向量","基本函数","数论与统计","数值与复数"};
inline constexpr const char* ConstantGroups[]={"普适常数","电磁常数","原子与原子核常数","物理与化学常数","采用值"};
inline constexpr const char* Models[]={"线性回归","二次回归","三次回归","对数回归","指数回归","幂回归","反比回归"};
inline constexpr const char* ModelForms[]={"a + bx","a + bx + cx²","a + bx + cx² + dx³","a + b ln(x)","a exp(bx)","a x^b","a + b/x"};
inline constexpr const char* Flags[]={"real","positive","negative","nonnegative","integer","nonzero"};
inline constexpr const char* FlagLabels[]={"实数","正数","负数","非负数","整数","非零"};
inline const Constant* constant(const Str& key) {
    for(auto& c:Constants) if(key==c.key) return &c;
    return nullptr;
}

struct Options {
    bool degree=false, complex=false, approximate=false, linear=false, expert=false;
    bool grid=true, ime=true, lowPower=false;
    int digits=12, precision=24, historyLimit=100, drawingLimit=10;
};
struct Value {
    Str raw, exact, approx;
    bool numeric=false, echo=false;
    Str show(bool decimal) const { return (numeric || echo || decimal) && !approx.empty()?approx:exact; }
    bool about(bool decimal) const { return numeric || ((decimal || echo) && !approx.empty() && approx!=exact); }
};
struct Binding { Str name; Strings params; Value value; Str definition{}; };
struct Assumption { Str name,flag; };
struct Session {
    Value ans,memory{"0","0","0"};
    Vec<Binding> bindings;
    Vec<Assumption> assumptions;
    const Binding* find(const Str& name) const {
        for(auto& b:bindings) if(b.name==name) return &b;
        return nullptr;
    }
};

struct Expr {
    enum Kind { Number, Name, Binary, Unary, Call, Vector } kind;
    Str name;
    Vec<int> args;
};
struct Syntax {
    Vec<Expr> nodes;
    Str error;
    int root=-1;
    bool parse(const Str& input);
};
struct Driver {
    // The only CAS port. The caller owns both buffers, including on failure.
    Str (*evaluate)(const Str& packet)=nullptr;
    bool (*cancelled)()=nullptr;
};
struct Result {
    Value value;
    Str error,note;
    explicit operator bool() const { return error.empty(); }
};
struct Operation {
    Str name;
    int minArgs,maxArgs;
    // Values are previously validated, compiled Giac arguments. Only trusted
    // firmware plugins can register a translation.
    Str (*translate)(const Strings&);
};
bool functionName(const Str& s);
struct Engine {
    Driver port;
    Vec<Operation> operations;
    Options opts;
    Session state;
    Str error;
    bool interrupted=false;
    Strings constraints;
    Str solveVariable;
    bool (*parse)(Syntax&,const Str&)=nullptr;
    // Raw expressions can only come from a plugin or a checked syntax tree.
    Str ask(const Str& code, bool allowUndefined=false);
    Value pair(const Str& raw,bool numeric=false);
    Str integral(const Str& expression,const Str& variable,const Str& low,const Str& high);
    Result run(const Str& input,bool commit=true);
    Result remember(const Str& input,int sign);
    Str compile(const Str& source,const Strings& local={},const Vec<Binding>* cells=nullptr);
    bool assume(const Str& name,const Str& flag);
    void clear(const Str& name);
    void reset();
    bool stopped();
};
Str visible(Str text);
Str reuseNumber(const Str& s);
Str renamed(Str text,const Str& source,const Str& target);
bool identifier(const Str& name);
bool numberLiteral(const Str& source,Str& code);
bool reusable(const Str& raw);
Str midExpression(const Str& values);
Str taskCall(const Task& task,const Strings& inputs);
} // namespace arc
