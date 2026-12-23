#include "base.hpp"

namespace arc {
namespace {
struct Token { Str text; bool gap=false; };
struct Parser {
    Syntax& tree;
    Vec<Token> tokens;
    int at=0, depth=0;
    int fail(const Str& msg) { if(tree.error.empty()) tree.error=msg; return -1; }
    bool lex(const Str& input) {
        if(count(input)>MaxInput) return fail("算式超过 4096 字节")>=0;
        Str s=normalized(input);
        bool gap=false;
        for(int i=0;i<count(s);) {
            if(space(s[i])) { ++i; gap=true; continue; }
            int a=i;
            if(digit(s[i]) || (s[i]=='.' && digit(s[i+1]))) {
                while(digit(s[i])) ++i;
                if(s[i]=='.' && s[i+1]!='*' && s[i+1]!='/' && s[i+1]!='^') {
                    ++i;
                    while(digit(s[i])) ++i;
                }
                if(s[i]=='e' || s[i]=='E') {
                    int j=i+1;
                    if(s[j]=='-' || s[j]=='+') ++j;
                    if(digit(s[j])) {
                        do { ++j; } while(digit(s[j]));
                        i=j;
                    }
                }
            } else if(alpha(s[i])) {
                while(word(s[i])) ++i;
                if(i-a>32) {fail("变量名最多 32 位");return false;}
            } else {
                if(!std::strchr("+-*/^%=!<>(),;[]:' .",s[i]) || s[i]==0) {
                    fail("含不支持的字符，请使用数学键盘"); return false;
                }
                ++i;
                if(oneOf(s.substr(a,2),":= <= >= != == .* ./ .^")) ++i;
            }
            if(count(tokens)>MaxNodes*2) {fail("算式太长，请分步输入");return false;}
            tokens.push_back({s.substr(a,i-a),gap});
            gap=false;
        }
        tokens.push_back({"",false});
        return true;
    }
    const Str& here() const {return tokens[at].text;}
    bool take(const Str& t) {if(here()!=t) return false; ++at; return true;}
    bool atom() const {
        auto& t=here();
        return !t.empty() && (alpha(t[0]) || digit(t[0]) || t=="(" || t=="[" || (t[0]=='.' && t.size()>1 && digit(t[1])));
    }
    int put(Expr::Kind kind,Str name,Vec<int> args={}) {
        if(count(tree.nodes)>=MaxNodes) return fail("算式节点过多，请分步计算");
        tree.nodes.push_back({kind,std::move(name),std::move(args)});
        return count(tree.nodes)-1;
    }
    int sequence() {
        Vec<int> rows, row;
        int width=0;
        if(take("]")) return put(Expr::Vector,"");
        for(;;) {
            int n=expression(0,true);
            if(n<0) return -1;
            row.push_back(n);
            if(count(row)>MaxRows) return fail("向量过长");
            if(take(",") || (tokens[at].gap && atom())) continue;
            if(here()!=";" && here()!="]") return fail("请用逗号分列、分号换行并补全 ]");
            if(rows.empty() && take("]")) return put(Expr::Vector,"",std::move(row));
            if(!width) width=count(row);
            if(count(row)!=width) return fail("矩阵各行列数要相同");
            if(width>MaxMatrix || count(rows)>=MaxMatrix) return fail("矩阵最大 12×12");
            int r=put(Expr::Vector,"",std::move(row));
            if(r<0) return -1;
            rows.push_back(r); row.clear();
            if(take("]")) break;
            ++at;
        }
        return put(Expr::Vector,"",std::move(rows));
    }
    int primary() {
        Str s=here();
        if(take("+") || take("-")) {
            int arg=expression(50);
            return arg<0?-1:put(Expr::Unary,s,{arg});
        }
        if(take("(")) {
            int arg=expression(0);
            if(!take(")")) return fail("缺少右括号 )");
            return arg;
        }
        if(take("[")) return sequence();
        if(!atom()) return fail(s.empty()?"请补全算式或模板参数":"请检查运算符或空参数");
        ++at;
        if(digit(s[0]) || s[0]=='.') return put(Expr::Number,s);
        if(s=="sqrt" && here()!="(" && atom()) {
            int arg=expression(60);
            return arg<0?-1:put(Expr::Call,s,{arg});
        }
        int j=at;
        while(tokens[j].text=="'") ++j;
        if(tokens[j].text!="(") return put(Expr::Name,s);
        s.append(j-at,'\''); at=j+1;
        Vec<int> args;
        if(!take(")")) {
            for(;;) {
                int a=expression(0);
                if(a<0) return -1;
                args.push_back(a);
                if(count(args)>32) return fail("参数太多");
                if(take(")")) break;
                if(!take(",")) return fail("请用逗号分隔参数并补全 )");
            }
        }
        return put(Expr::Call,s,std::move(args));
    }
    int expression(int min,bool matrix=false) {
        if(++depth>MaxDepth) return fail("括号或幂嵌套过深");
        int left=primary();
        if(left<0) return -1;
        for(;;) {
            Str op=here();
            if(op=="!" || op=="'") {
                ++at; left=put(Expr::Unary,op,{left});
                if(left<0) return -1;
                continue;
            }
            bool implicit=atom();
            if(matrix && tokens[at].gap && implicit) break;
            if(implicit) {
                if(tree.nodes[left].kind==Expr::Number && (digit(op[0]) || op[0]=='.'))
                    return fail("数字之间缺少运算符");
                op="*";
            }
            int power=op==":="?1:oneOf(op,"= == != < > <= >=")?10:
                oneOf(op,"+ -")?20:oneOf(op,"* / % .* ./")?30:oneOf(op,"^ .^")?60:-1;
            if(power<min) break;
            if(!implicit) ++at;
            int right=expression(power==60?60:power+1,matrix);
            if(right<0) return -1;
            left=put(Expr::Binary,op=="=="?"=":op,{left,right});
            if(left<0) return -1;
        }
        --depth;
        return left;
    }
};
}
bool Syntax::parse(const Str& input) {
    nodes.clear(); root=-1; error.clear();
    Parser p{*this,{}};
    if(!p.lex(input)) return false;
    root=p.expression(0);
    if(root>=0 && !p.here().empty()) p.fail("请检查多余的括号、逗号或运算符");
    return root>=0 && error.empty();
}

bool identifier(const Str& s) {
    if(s.empty() || count(s)>32 || !alpha(s.front())) return false;
    for(char c:s) if(!word(c)) return false;
    return !oneOf(s,"pi e inf infinity i Ans M ans undef nan");
}

// Write a decimal as a base-ten integer ratio. Giac reduces it exactly.
bool numberLiteral(const Str& source,Str& code) {
    Str s=source;
    size_t e=s.find_first_of("eE");
    int exponent=0;
    if(e!=Str::npos) {
        Str exp=s.substr(e+1);
        bool neg=!exp.empty() && exp[0]=='-';
        if(!exp.empty() && (neg || exp[0]=='+')) exp.erase(0,1);
        exponent=natural(exp,1000);
        if(exponent<0) return false;
        if(neg) exponent=-exponent;
        s.resize(e);
    }
    if(s.size()>512) return false;
    size_t dot=s.find('.');
    if(dot!=Str::npos) {
        exponent-=count(s)-int(dot)-1;
        s.erase(dot,1);
    }
    if(s.empty()) return false;
    for(char ch:s) if(!digit(ch)) return false;
    size_t first=s.find_first_not_of('0');
    if(first==Str::npos) {code="0"; return true;}
    s.erase(0,first);
    code=exponent==0?s:"("+s+(exponent>0?"*10^":"/10^")+number(std::abs(exponent))+")";
    return true;
}
Str taskCall(const Task& task,const Strings& v) {
    if(task.name==Str("system") && v.size()==4) return "solve(["+v[0]+","+v[1]+"],["+v[2]+","+v[3]+"])";
    return Str(task.name)+"("+join(v)+")";
}
} // namespace arc
