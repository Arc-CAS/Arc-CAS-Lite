#include "base.hpp"

namespace arc {
namespace {
// Each spelling maps to a Giac primitive or to a composition of Giac primitives.
// Ranges only describe user syntax. They do not implement numerical algorithms.
struct Rule { const char* aliases; int lo,hi; const char* target; };
constexpr Rule rules[]={
    {"sin cos tan cot sec csc asin acos atan acot sinh cosh tanh asinh acosh atanh exp sqrt abs sign floor ceil re im arg erf erfc sinc",1,1,nullptr},
    {"atan2",2,2,nullptr},{"Abs",1,1,"abs"},{"conjugate conj",1,1,"conj"},
    {"ln log",1,2,"ln"},{"log10",1,1,"log10"},{"root nthroot",2,2,"root"},{"cbrt",1,1,"cbrt"},
    {"frac",1,2,"frac"},{"piecewise",3,3,"piecewise"},{"approx vpa N evalf",1,2,"evalf"},
    {"min max",1,32,nullptr},{"factorial",1,1,nullptr},{"gcd lcm",2,2,nullptr},
    {"mod rem",2,2,"irem"},{"nCr binomial",2,2,"binomial"},{"nPr",2,2,"perm"},
    {"mean median variance",1,1,nullptr},{"std stddev",1,1,"stddev"},
    {"simplify factor expand collect",1,2,nullptr},{"trigsimp",1,1,"tsimplify"},
    {"cancel together radsimp normal",1,1,"normal"},{"expand_trig",1,1,"trigexpand"},
    {"apart partfrac",1,2,"partfrac"},{"subs subst",3,3,"subst"},
    {"solve solveset",1,2,"solve"},{"nsolve fsolve",3,3,"fsolve"},
    {"ode dsolve desolve",2,5,"desolve"},
    {"diff derivative partial",2,3,"diff"},{"int integrate integral",2,4,"integrate"},
    {"limit lim leftlimit rightlimit",3,3,"limit"},{"sum symsum",4,4,"sum"},
    {"prod product",4,4,"product"},{"taylor series",4,4,"series"},
    {"laplace ilaplace",3,3,nullptr},{"grad gradient",2,2,"grad"},
    {"hessian jacobian",2,2,nullptr},{"matrix Matrix",1,1,"matrix"},
    {"det inv transpose rank trace rref",1,1,nullptr},{"norm",1,1,"frobenius_norm"},
    {"eig eigenvals",1,1,"eigenvals"},{"eye",1,1,"idn"},{"dot cross",2,2,nullptr},
    {"phys",1,1,"phys"}
};
const Rule* lookup(const Str& s) {
    for(auto& r:rules) if(oneOf(s,r.aliases)) return &r;
    return nullptr;
}
bool named(const Strings& names,const Str& name) {
    return std::find(names.begin(),names.end(),name)!=names.end();
}
Str paren(const Str& s) {return "("+s+")";}
Str symbol(const Str& s) {return "arcv"+s;}
int smallInteger(const Expr& e,int bound) {
    return e.kind==Expr::Number?natural(e.name,bound):-1;
}
struct Compiler {
    Engine& cas;
    const Vec<Expr>& nodes;
    Strings bound;
    const Vec<Binding>* cells;
    Str dependent, independent;
    int level=0;
    Str fail(const Str& message) { if(cas.error.empty()) cas.error=message; return {}; }
    Str value(const Value& v) {
        if(v.raw.empty()) return fail("请先执行一次计算");
        if(!reusable(v.raw)) return fail("该结果无法直接带入，请选择原式");
        return paren(v.numeric?reuseNumber(v.raw):v.raw);
    }
    Str name(const Str& s) {
        if(s=="pi" || s=="i") return s;
        if(s=="e") return "exp(1)";
        if(s=="inf" || s=="infinity") return "+infinity";
        if(s=="Ans" || s=="ans") return value(cas.state.ans);
        if(s=="M") return value(cas.state.memory);
        if(!identifier(s)) return fail("无效的变量名");
        if(named(bound,s)) return symbol(s);
        if(cells) for(auto& c:*cells) if(c.name==s) return value(c.value);
        auto* b=cas.state.find(s);
        if(b && b->params.empty()) return value(b->value);
        return symbol(s);
    }
    bool bind(int id,bool vector) {
        auto& n=nodes[id];
        if(vector && n.kind==Expr::Vector && !n.args.empty() && count(n.args)<=8) {
            Strings used;
            for(int k:n.args) {
                if(named(used,nodes[k].name) || !bind(k,false)) return false;
                used.push_back(nodes[k].name);
            }
            return true;
        }
        if(n.kind!=Expr::Name || !identifier(n.name)) return false;
        bound.push_back(n.name);
        return true;
    }
    Str derivative(const Str& target,int primes,const Expr& n) {
        Strings args;
        for(int id:n.args) args.push_back(emit(id));
        if(!dependent.empty() && target==dependent) {
            if(args.size()!=1) return fail("微分方程需指定一个自变量");
            Str fn=symbol(target)+"("+args.front()+")";
            return primes?"diff("+fn+","+args.front()+","+number(primes)+")":fn;
        }
        auto* fn=cas.state.find(target);
        if(fn && !fn->params.empty()) {
            if(args.size()!=fn->params.size() || (primes && args.size()!=1) || primes>30)
                return fail("请检查函数的参数个数或求导阶数");
            if(!reusable(fn->value.raw)) return fail("函数体不能重新代入");
            Strings variables;
            for(auto& a:fn->params) variables.push_back(symbol(a));
            if(!primes && !fn->definition.empty())
                return "(("+join(variables)+")->"+fn->definition+")("+join(args)+")";
            Str body=fn->value.raw;
            if(primes) body="diff("+body+","+variables.front()+","+number(primes)+")";
            return "subst("+body+","+list(variables)+","+list(args)+")";
        }
        if(!primes && args.size()==1 && (target.size()==1 || fn || oneOf(target,"pi Ans M")))
            return paren(name(target)+"*"+paren(args[0]));
        if(oneOf(target,"pdsolve pde pdesolve")) return fail("本版 Giac 无通用偏微分方程求解器");
        return fail("未识别函数 "+target+"，请从运算目录选择");
    }
    Str requireNatural(const Str& source,int high) {
        Str value=source;
        if(natural(value,high)<0) value=cas.ask(source);
        if(natural(value,high)<0) return fail("请输入 0 到 "+number(high)+" 的整数");
        return value;
    }
    bool checkShape(const Str& f,const Strings& args) {
        if(oneOf(f,"det inv trace eigenvals rank rref transpose")) {
            auto dims=unlist(cas.ask("dim("+args[0]+")"));
            if(dims.size()!=2 || natural(dims[0],12)<1 || natural(dims[1],12)<1) {
                fail("请提供不超过 12×12 的矩阵");return false;
            }
            if(oneOf(f,"det inv trace eigenvals") && dims[0]!=dims[1]) {
                fail("此运算需要行数与列数相同的方阵");return false;
            }
        }
        if(oneOf(f,"dot cross mean median stddev variance")) {
            int length=-1;
            for(auto& arg:args) {
                Str v=cas.ask(arg);
                Strings list=unlist(v);
                if(list.empty() || count(list)>MaxRows) {fail("请填写一维数据列表");return false;}
                for(auto& part:list) if(has(part,"[")) {fail("请使用一维向量");return false;}
                if(f=="cross" && list.size()!=3) {fail("叉积需要两个三维向量");return false;}
                if(length>0 && length!=count(list)) {fail("两个向量的长度需要相同");return false;}
                length=count(list);
            }
        }
        return true;
    }
    Str call(const Expr& n) {
        Str key=n.name;
        int primes=0;
        while(!key.empty() && key.back()=='\'') { key.pop_back(); ++primes; }
        const Rule* rule=lookup(key);
        if(!rule && !primes) for(auto& extra:cas.operations) if(extra.name==key) {
            if(count(n.args)<extra.minArgs || count(n.args)>extra.maxArgs) return fail("扩展运算的参数个数不正确");
            Strings values;
            for(int arg:n.args) values.push_back(emit(arg));
            if(!cas.error.empty()) return {};
            return extra.translate(values);
        }
        if(!rule || primes) return derivative(key,primes,n);
        int size=count(n.args);
        Str f=rule->target?rule->target:key;
        if(size<rule->lo || size>rule->hi || (f=="integrate" && size==3) ||
           ((f=="simplify" || f=="expand") && size!=1))
            return fail("请检查 "+key+" 的参数个数");
        auto arg=[&](int i)->const Expr& { return nodes[n.args[i]]; };
        if(f=="phys") {
            auto* c=constant(arg(0).name);
            if(!c || arg(0).kind!=Expr::Name) return fail("请从科学常数列表选择");
            Syntax expr;
            if(!expr.parse(c->source)) return fail("常数定义无效");
            Compiler fixed{cas,expr.nodes,{},nullptr,{},{}};
            return paren(fixed.emit(expr.root));
        }
        if(f=="desolve") {
            Str y=arg(1).name,x="x";
            if(arg(1).kind==Expr::Call && arg(1).args.size()==1 &&
               nodes[arg(1).args[0]].kind==Expr::Name) x=nodes[arg(1).args[0]].name;
            else if(arg(1).kind!=Expr::Name) return fail("请指定因变量，如 y");
            if(size>=3) {
                if(arg(2).kind!=Expr::Name) return fail("请指定自变量，如 x");
                x=arg(2).name;
            }
            if(!identifier(x) || !identifier(y) || x==y) return fail("自变量和因变量须不同");
            auto prev=bound;
            auto old=dependent;
            bound.push_back(y); bound.push_back(x); dependent=y;
            Str eq=emit(n.args[0]);
            bound=std::move(prev); dependent=old;
            if(!has(eq,"'") && !has(eq,"diff(")) return fail("微分方程缺少导数，如 y'");
            if(size>=4) {
                eq="["+eq+","+symbol(y)+"(0)="+emit(n.args[3]);
                if(size==5) eq+=","+symbol(y)+"'(0)="+emit(n.args[4]);
                eq+="]";
            }
            return "desolve("+eq+","+symbol(x)+","+symbol(y)+")";
        }
        if(f=="diff" && size==3 && (smallInteger(arg(2),30)<1))
            return fail("求导阶数需为 1–30 的整数");
        if(f=="series" && smallInteger(arg(3),30)<0) return fail("展开次数需为 0–30 的整数");
        if(f=="idn" && smallInteger(arg(0),12)<1) return fail("单位矩阵阶数为 1–12");
        if(f=="factorial" && arg(0).kind==Expr::Number && smallInteger(arg(0),1000)<0)
            return fail("阶乘请使用不超过 1000 的非负整数");
        if(f=="evalf" && size==2 && smallInteger(arg(1),80)<2) return fail("有效位数为 2–80");
        if((f=="sum" || f=="product") && arg(2).kind==Expr::Number && arg(3).kind==Expr::Number) {
            int a=smallInteger(arg(2),10000000), b=smallInteger(arg(3),10000000);
            if(a<0 || b<0 || std::abs(a-b)>100000) return fail("请缩小求和或连乘范围");
        }
        bool scoped=oneOf(f,"diff integrate sum product limit series solve fsolve grad hessian jacobian laplace ilaplace subst");
        size_t base=bound.size();
        if(scoped && size==1) bound.push_back("x");
        if(scoped && size>=2 && !bind(n.args[1],oneOf(f,"solve grad hessian jacobian subst"))) {
            bound.resize(base);
            return fail("请填写变量名或变量列表");
        }
        if(f=="solve" && level==1 && bound.size()==base+1)
            cas.solveVariable=symbol(bound.back());
        Strings a;
        for(int i=0;i<size;++i) {
            if(i==2) bound.resize(base);
            a.push_back(emit(n.args[i]));
        }
        bound.resize(base);
        if(!cas.error.empty()) return {};
        auto invoke=[&](const Str& cmd) { return cmd+"("+join(a)+")"; };
        if(!checkShape(f,a)) return {};
        if(f=="matrix") {
            if(unlist(cas.ask("dim("+a[0]+")")).size()!=2) return fail("请填写矩阵");
            return a[0];
        }
        if(f=="binomial" || f=="perm") {
            for(auto& arg:a) arg=requireNatural(arg,1000);
            if(!cas.error.empty()) return {};
            if(natural(a[0],1000)<natural(a[1],1000)) return fail("选取数不能超过总数");
        }
        if(f=="factorial") {
            a[0]=requireNatural(a[0],1000);
            if(!cas.error.empty()) return {};
        }
        if(f=="irem") {
            auto value=cas.ask(a[1]);
            if(value=="0") return fail("除数不能为零");
        }
        if(f=="integrate" && size==4 && !cas.opts.complex) {
            Str value=cas.integral(a[0],a[1],a[2],a[3]);
            if(!cas.error.empty()) return {};
            if(reusable(value)) return paren(value);
        }
        if(!cas.solveVariable.empty() && has(a[0],cas.solveVariable) && !cas.opts.complex) {
            if(f=="sqrt") cas.constraints.push_back("("+a[0]+">=0)");
            if(f=="ln" || f=="log10") cas.constraints.push_back("("+a[0]+">0)");
        }
        if(f=="solve" && size==1) a.push_back(symbol("x"));
        if(f=="solve" && cas.opts.complex) f="csolve";
        if(f=="fsolve") return "fsolve("+a[0]+","+a[1]+",evalf("+a[2]+","+number(cas.opts.precision)+"))";
        if(f=="limit" && key!="limit" && key!="lim") a.push_back(key=="leftlimit"?"-1":"1");
        if(f=="series") return "convert(series("+a[0]+","+a[1]+"="+a[2]+","+a[3]+"),polynom)";
        if(f=="jacobian") return "tran("+invoke("grad")+")";
        if(f=="eigenvals") return "["+invoke(f)+"]";
        if(f=="evalf" && a.size()==1) a.push_back(number(cas.opts.precision));
        if(f=="median") return midExpression(a[0]);
        if(oneOf(f,"stddev mean variance")) return "normal("+invoke(f)+")";
        if(f=="piecewise") std::swap(a[0],a[1]);
        if(f=="root" || f=="cbrt") {
            if(f=="cbrt") a.push_back("3");
            if(a[1]=="0") return fail("根指数不能为零");
            return cas.opts.complex?"simplify(("+a[0]+")^(1/("+a[1]+")))":"simplify(surd("+a[0]+","+a[1]+"))";
        }
        if(f=="log10" || (f=="ln" && size==2)) {
            if(size==1) a.push_back("10");
            if(a[1]=="1" || a[1]=="0") return fail("对数底数须为正且不等于 1");
            return "simplify(ln("+a[0]+")/ln("+a[1]+"))";
        }
        if(f=="frac" && size==2) return "("+a[0]+")/("+a[1]+")";
        if(cas.opts.degree && oneOf(f,"sin cos tan cot sec csc")) a[0]="pi*("+a[0]+")/180";
        if(cas.opts.degree && oneOf(f,"asin acos atan atan2 acot"))
            return "normal(180*"+invoke(f)+"/pi)";
        return invoke(f);
    }
    Str node(const Expr& n) {
        auto& key=n.name;
        switch(n.kind) {
        case Expr::Number: {
            Str literal;
            if(!numberLiteral(key,literal)) return fail("数字太长或指数超出限制");
            return literal;
        }
        case Expr::Name:return name(key);
        case Expr::Vector: {
            Strings parts;
            int width=-1, bytes=0;
            for(int id:n.args) {
                auto& item=nodes[id];
                if(item.kind==Expr::Vector) {
                    if(width<0) width=count(item.args);
                    if(width!=count(item.args) || count(n.args)>MaxMatrix || width>MaxMatrix)
                        return fail("请检查矩阵形状，最大 12×12");
                }
                Str part=emit(id);
                if(!cas.error.empty() || (bytes+=count(part))>MaxRequest) return fail("向量过长");
                parts.push_back(std::move(part));
            }
            return list(parts);
        }
        case Expr::Unary: {
            const Expr& child=nodes[n.args[0]];
            if(key=="!" && (child.name=="!" || (child.kind==Expr::Number && smallInteger(child,1000)<0)))
                return fail("阶乘请使用不超过 1000 的非负整数");
            Str a=emit(n.args[0]);
            if(key=="'") return dependent.empty()?"conj(tran("+a+"))":a+"'";
            if(key=="!") {
                Str v=requireNatural(a,1000);
                if(!cas.error.empty()) return {};
                return "factorial("+v+")";
            }
            return paren(key+a);
        }
        case Expr::Binary: {
            if(key==":=") return fail("赋值只能写在最外层");
            auto& rhs=nodes[n.args[1]];
            if((key=="^" || key==".^") && rhs.kind==Expr::Number) {
                double exponent;
                if(!real(rhs.name,exponent) || exponent>10000) return fail("幂指数过大，请分步计算");
            }
            Str a=emit(n.args[0]), b=emit(n.args[1]);
            if((key=="/" || key=="./" || key=="%") && b=="0") return fail("除数不能为零");
            if(!cas.solveVariable.empty() && !cas.opts.complex) {
                if(key=="/" && has(b,cas.solveVariable)) cas.constraints.push_back("(("+b+")^2>0)");
                if(key=="^" && has(a,cas.solveVariable) && starts(b,"(-")) cas.constraints.push_back("(("+a+")^2>0)");
            }
            if((key=="^" || key==".^") && rhs.kind!=Expr::Number && !has(b,"arcv") && !has(b,"[") && !has(b,"infinity")
                && !has(b,"evalf(")) {
                Str boundCheck=cas.ask("evalb(abs("+b+")>10000)",true);
                if(boundCheck=="true" || boundCheck=="1") return fail("幂指数过大，请分步计算");
            }
            if(key=="%") {
                if(cas.ask(b)=="0") return fail("除数不能为零");
                return "irem("+a+","+b+")";
            }
            if(key=="!=" && !cas.solveVariable.empty() && !cas.opts.complex)
                return "(("+a+"-"+b+")^2>0)";
            return paren(a+key+b);
        }
        case Expr::Call:return call(n);
        }
        return fail("未知语法");
    }
    Str emit(int id) {
        if(!cas.error.empty()) return {};
        if(++level>96) return fail("算式嵌套过深，请拆分计算");
        Str out=node(nodes[id]);
        --level;
        if(count(out)>MaxRequest) return fail("展开变量后算式过长");
        return out;
    }
};
}
Str Engine::compile(const Str& source,const Strings& local,const Vec<Binding>* cells) {
    constraints.clear();solveVariable.clear();
    Syntax tree;
    if(!(parse?parse(tree,source):tree.parse(source))) {error=tree.error;return {};}
    Compiler compiler{*this,tree.nodes,local,cells,{},{}};
    return compiler.emit(tree.root);
}
Str midExpression(const Str& values) {
    return "((arcdata)->mean(sort(arcdata)[iquo(size(arcdata)-1,2)..iquo(size(arcdata),2)]))("+values+")";
}
bool functionName(const Str& s) { return lookup(s)!=nullptr; }
} // namespace arc
