#include "base.hpp"

namespace arc {
namespace {
bool token(const Str& s,const Str& key) {
    for(size_t i=0;(i=s.find(key,i))!=Str::npos;++i)
        if((i==0 || !word(s[i-1])) && !word(s[i+key.size()])) return true;
    return false;
}
Str shortNumbers(Str text) {
    for(int i=0;i<count(text);++i) {
        if(text[i]!='.' || !digit(text[i+1])) continue;
        int j=i+1;
        while(digit(text[j])) ++j;
        int end=j;
        while(j>i+1 && text[j-1]=='0') --j;
        if(j==i+1) --j;
        if(j!=end) text.erase(j,end-j);
    }
    return text;
}
Str clean(Str s) {
    replaceAll(s,"list[","["); replaceAll(s,"matrix[","[");
    replaceAll(s,"−","-");
    return trim(s);
}
Str stripped(Str s) {
    s=normalized(s);
    s.erase(std::remove_if(s.begin(),s.end(),space),s.end());
    return s;
}
bool finiteFloat(const Str& s) {
    for(int i=0;i<count(s);++i) {
        if(s[i]=='.' && i && digit(s[i-1]) && s[i+1]!='.') return true;
        if((s[i]=='e'||s[i]=='E') && i && digit(s[i-1]) && (s[i+1]=='+'||s[i+1]=='-'||digit(s[i+1]))) return true;
    }
    return false;
}
Str asCondition(const Str& name,const Str& flag) {
    if(flag=="positive") return name+">0";
    if(flag=="negative") return name+"<0";
    if(flag=="nonnegative") return name+">=0";
    if(flag=="nonzero") return name+"<0 or "+name+">0";
    if(flag=="integer" || flag=="real") return name+","+flag;
    return {};
}
}

Str reuseNumber(const Str& s) {
    // Decimal parsing in the embedded engine can start at double precision.
    // Re-enter a numeric scalar via Giac's own exact-ratio -> MPFR conversion.
    if(s.empty() || !finiteFloat(s)) return s;
    bool minus=s.front()=='-';
    Str magnitude=minus?s.substr(1):s;
    int digits=0;
    for(char c:magnitude) {
        if(c=='E' || c=='e') break;
        if(c=='.') continue;
        if(!digit(c)) return s;
        if(c!='0' || digits) ++digits;
    }
    Str literal;
    if(digits<15 || !numberLiteral(magnitude,literal)) return s;
    return "evalf("+Str(minus?"-":"")+literal+","+number(std::min(digits,80))+")";
}
Str renamed(Str text,const Str& source,const Str& target) {
    for(size_t i=0;(i=text.find(source,i))!=Str::npos;) {
        if((!i || !word(text[i-1])) && !word(text[i+source.size()])) {
            text.replace(i,source.size(),target);i+=target.size();
        } else i+=source.size();
    }
    return text;
}
Str visible(Str s) {
    replaceAll(s,"arcv","");
    replaceAll(s,"+infinity","inf"); replaceAll(s,"infinity","inf");
    return s;
}

// Snapshots and previous results are data, never a second Giac command source.
// Reject unrecognized engine notation when a user asks to reuse it as input.
bool reusable(const Str& s) {
    if(s.empty() || count(s)>MaxValue) return false;
    Str stack;
    for(int i=0;i<count(s);) {
        char c=s[i++];
        if(alpha(c)) {
            int start=i-1;
            while(word(s[i])) ++i;
            Str name=s.substr(start,i-start);
            if(starts(name,"arcv") && identifier(name.substr(4))) continue;
            if((starts(name,"c_") || starts(name,"n_")) && natural(name.substr(2),999)>=0) continue;
            if((name[0]=='e'||name[0]=='E') && start>0 && digit(s[start-1])
                && (name.size()==1 || natural(name.substr(1),99999)>=0)) continue;
            if(oneOf(name,"pi infinity i exp sqrt ln sin cos tan cot sec csc asin acos atan acot sinh cosh tanh asinh acosh atanh sign floor ceil re im abs arg erf atan2 conj piecewise LambertW and or not rootof surd factorial gamma Gamma Ei Si Ci fresnel_sin fresnel_cos lnGamma zeta Heaviside Dirac atan2 sinhc sinc")) continue;
            return false;
        }
        if(c=='[' || c=='(') {stack+=c; if(stack.size()>64) return false; continue;}
        if(c==']' || c==')') {
            if(stack.empty() || stack.back()!=(c==']'?'[':'(')) return false;
            stack.pop_back(); continue;
        }
        if(c==',' && stack.empty()) return false;
        if(!c || (!digit(c) && !std::strchr("+-*/^.,<>=! ",c))) return false;
    }
    return stack.empty() && !has(s,"//") && !has(s,"/*") && !has(s,"*/") &&
           !has(s,"=>") && !has(s,"->") && !has(s,"..");
}

bool Engine::stopped() {
    if(interrupted || (port.cancelled && port.cancelled())) {
        error="已停止计算"; interrupted=true; return true;
    }
    return false;
}
Str Engine::ask(const Str& code,bool allowUndefined) {
    if(!error.empty() || stopped()) return {};
    if(code.empty() || count(code)>MaxRequest) {error="算式过长，请拆分后再试";return {};}
    if(!port.evaluate) {error="Giac 引擎尚未就绪";return {};}
    // A single-item vector avoids caseval turning an equality into a store,
    // or concatenating an approximate result to an exact scalar with '='.
    Str result=trim(port.evaluate("["+code+"]"));
    if(stopped()) return {};
    if(result.size()<2 || result.front()!='[' || result.back()!=']' || has(result,"GIAC_ERROR") || has(result,"Error:")) {
        if(has(result,"invertible")) error="矩阵不可逆，请检查行列式";
        else if(has(result,"size") || has(result,"dimension")) error="请检查向量或矩阵的维度";
        else if(has(result,"memory") || has(result,"Stack")) error="可用内存不足，请拆分计算";
        else error="Giac 无法完成计算，请检查参数和定义域";
        return {};
    }
    if(has(result,"Parse_string_too_large")) {error="算式超过设备解析容量";return {};}
    if(count(result)>MaxRequest) {error="结果过长，请缩小计算范围";return {};}
    result=clean(result.substr(1,result.size()-2));
    if(!allowUndefined && (result.empty() || has(result,"\"") || token(result,"undef") ||
        token(result,"nan") || result=="infinity")) {
        error=has(code,"limit(")?"极限不存在或未能确定":"结果无定义，请检查除数和定义域";
        return {};
    }
    return result;
}

Value Engine::pair(const Str& raw,bool numeric) {
    Value v;
    if(!error.empty()) return v;
    if(raw.empty() || count(raw)>MaxValue) {error="该结果太长，请分步计算";return v;}
    v.raw=raw; v.exact=visible(raw);
    v.numeric=numeric || finiteFloat(raw);
    if(v.numeric) {v.approx=shortNumbers(v.exact);return v;}
    if(reusable(raw) && !has(raw,"c_") && !has(raw,"n_") && !has(raw,"infinity") &&
       !has(raw,">") && !has(raw,"<") && !has(raw,"=") && !has(raw,"piecewise(") &&
       (has(raw,"/") || has(raw,"pi") || has(raw,"sqrt(") ||
        (!has(raw,"arcv") && (has(raw,"(") || has(raw,"^"))))) {
        Str approx=ask("evalf("+raw+","+number(opts.digits)+")");
        if(!interrupted) error.clear(); // A missing decimal does not invalidate an exact result.
        if(!approx.empty()) v.approx=shortNumbers(visible(approx));
    }
    return v;
}

void Engine::clear(const Str& name) {
    auto& vars=state.bindings;
    vars.erase(std::remove_if(vars.begin(),vars.end(),[&](auto& b){return b.name==name;}),vars.end());
    auto& flags=state.assumptions;
    for(auto i=flags.begin();i!=flags.end();++i) if(i->name==name) {
        ask("purge(arcv"+name+")",true);
        flags.erase(i); break;
    }
}
void Engine::reset() {
    error.clear();interrupted=false;
    for(auto& entry:state.assumptions) ask("purge(arcv"+entry.name+")",true);
    state=Session{};
}
bool Engine::assume(const Str& name,const Str& flag) {
    Str cond=asCondition("arcv"+name,flag);
    if(!identifier(name) || functionName(name) || cond.empty()) {error="请检查变量名与假设条件";return false;}
    auto& v=state.assumptions;
    auto it=std::find_if(v.begin(),v.end(),[&](auto& p){return p.name==name;});
    if(it==v.end() && v.size()>=32) {error="最多 32 个假设";return false;}
    if(it!=v.end()) ask("purge(arcv"+name+")",true);
    ask("assume("+cond+")");
    if(!error.empty()) {
        if(it!=v.end() && !interrupted) {
            Str why=error;error.clear(); ask("assume("+asCondition("arcv"+name,it->flag)+")"); error=why;
        }
        return false;
    }
    if(it==v.end()) v.push_back({name,flag}); else it->flag=flag;
    return true;
}
Result Engine::run(const Str& input,bool commit) {
    error.clear(); interrupted=false;
    Result out;
    auto fail=[&](const Str& message) {Result r;r.error=message;return r;};
    Str s=trim(normalized(input));
    if(s.empty()) return fail("请先输入算式");
    if(count(s)>MaxInput) return fail("输入最多 4096 字节");
    if(starts(s,"clear(") || starts(s,"assume(")) {
        if(!commit) return fail("此处不能改变会话");
        bool remove=starts(s,"clear(");
        if(s.back()!=')') return fail("缺少右括号");
        int begin=remove?6:7;
        Str body=s.substr(begin,count(s)-begin-1);
        Strings args=split(body,',');
        Str name=trim(args[0]);
        if(!identifier(name) || count(args)!=(remove?1:2)) return fail("请检查变量名和参数个数");
        if(remove) clear(name); else assume(name,trim(args[1]));
        if(!error.empty()) return fail(error);
        out.value=pair("arcv"+name);
        out.note=remove?"已清除变量、函数和假设":"假设已保存，历史结果保持原值";
        return out;
    }
    Str target;
    Strings params;
    size_t assignment=s.find(":=");
    if(assignment!=Str::npos) {
        if(!commit) return fail("此处不能赋值");
        Str def=trim(s.substr(0,assignment));
        s=trim(s.substr(assignment+2));
        size_t pos=def.find('(');
        target=trim(def.substr(0,pos));
        if(!identifier(target) || functionName(target)) return fail("请换用未保留的变量名");
        for(auto& extra:operations) if(extra.name==target) return fail("名称已被扩展运算使用");
        if(pos!=Str::npos) {
            if(def.back()!=')') return fail("函数参数需要右括号");
            for(auto& p:split(def.substr(pos+1,def.size()-pos-2),',')) {
                p=trim(p);
                if(!identifier(p) || p==target || std::find(params.begin(),params.end(),p)!=params.end())
                    return fail("函数参数须为不同的变量");
                params.push_back(p);
            }
            if(params.size()>4) return fail("函数最多 4 个参数");
        }
        int total=0;
        for(auto& b:state.bindings) if(b.name!=target && b.params.empty()==params.empty()) ++total;
        if(total>=(params.empty()?32:16)) return fail("变量或函数已满，请先清理");
    }
    Str code=compile(s,params);
    if(!error.empty()) return fail(error);
    Str definition;
    if(!params.empty() && reusable(code)) definition=code;
    bool solver=starts(code,"solve(") || starts(code,"csolve(");
    bool numeric=has(code,"fsolve(") || has(code,"evalf(");
    if(starts(code,"integrate(")) code="add_autosimplify("+code+")";
    if(starts(code,"diff(")) code="normal("+code+")";
    if(starts(code,"(") && !has(code,"=") && !has(code,"<") && !has(code,">") &&
       !has(code,"[") && !numeric && !has(code,"piecewise(")) code="regroup("+code+")";
    bool periodic=solver && (has(code,"sin(") || has(code,"cos(") || has(code,"tan("));
    if(periodic) ask("all_trig_solutions(1)");
    // Giac's polynomial fsolve path also consults the context precision,
    // independently of the initial seed's precision. Scope both to this job.
    const bool highPrecision=has(code,"fsolve(");
    if(highPrecision) ask("Digits:="+number(opts.precision));
    Str raw=ask(code);
    if(highPrecision && port.evaluate) port.evaluate("[Digits:=12]");
    if(periodic && port.evaluate) port.evaluate("[all_trig_solutions(0)]");
    if(!error.empty()) return fail(error);
    bool identity=solver && !solveVariable.empty() && raw=="["+solveVariable+"]";
    if(identity && !constraints.empty()) {
        std::sort(constraints.begin(),constraints.end());
        constraints.erase(std::unique(constraints.begin(),constraints.end()),constraints.end());
        raw=ask("solve("+join(constraints," and ")+","+solveVariable+")");
        if(!error.empty()) return fail(error);
        identity=false;
    }
    if(!opts.complex && token(raw,"i") && !has(code,"desolve("))
        return fail("结果含虚数，可在设置中选择复数域");
    if((raw=="+infinity" || raw=="-infinity") && !has(code,"limit(") && !has(code,"infinity"))
        return fail("结果发散或不在定义域内");
    if(!target.empty() && !reusable(raw)) return fail("该结果不能安全地保存为变量");
    out.value=pair(raw,numeric);
    if(!error.empty()) return fail(error);
    auto& v=out.value;
    if(!has(raw,"arcv") && !v.approx.empty() && v.approx!=v.exact && stripped(s)==stripped(v.exact)) v.echo=true;
    if(solver) {
        if(identity) {
            v.exact=opts.complex?"ℂ":"ℝ";v.raw.clear();v.approx.clear();
            out.note="恒等式，请核对原式定义域与当前假设";
        } else if(raw=="[]") out.note="当前数域未找到解";
        else if(has(raw,"arcv")) out.note="条件解，请核对取值范围";
        else if(v.numeric) out.note="数值候选解，请检查原式和搜索区间";
        else if(periodic) out.note=has(raw,"n_")?"n 为任意整数，请留意周期":"Giac 返回代表解，请考虑周期";
        else out.note="解的个数 "+number(count(unlist(raw)));
    } else if(has(raw,"integrate(") || has(raw,"desolve(") || has(raw,"limit(") || has(raw,"sum("))
        out.note="Giac 保留了部分未求值的表达式";
    else if(starts(s,"int(") || starts(s,"integrate(") || starts(s,"integral(")) {
        if(split(s.substr(s.find('(')+1),',',true).size()==2) out.note="一个原函数，通解可加任意常数 C";
    }
    if(commit) {
        if(!target.empty()) {
            auto& vars=state.bindings;
            auto it=std::find_if(vars.begin(),vars.end(),[&](auto& b){return b.name==target;});
            if(v.raw.empty()) return fail("当前结果不能赋值");
            Binding b{target,params,v,definition};
            if(it==vars.end()) vars.push_back(b); else *it=b;
            out.note="已保存 "+target+(params.empty()?Str():"("+join(params)+")");
        }
        if(!v.raw.empty()) state.ans=v;
    }
    return out;
}
Str Engine::integral(const Str& original,const Str& name,const Str& low,const Str& high) {
    // Definite integration has a local axis, even if a global assumption
    // excludes part of the interval. Protect the bounds' outer scope.
    const Str variable="arcaxis";
    Str expression=renamed(original,name,variable);
    auto part=[&](const Str& a,const Str& b) {
        Str result=ask("integrate("+expression+","+variable+","+a+","+b+")");
        if(has(result,"infinity") || result=="undef" || (result.empty() && !interrupted))
            error="积分发散或未能确认收敛";
        return result;
    };
    // Some releases return a Cauchy principal value across an interior pole.
    // Ask Giac for singularities and evaluate each improper integral separately.
    if(!has(expression,"/") && !has(expression,"^") && !has(expression,"tan(") &&
       !has(expression,"cot(") && !has(expression,"sec(") && !has(expression,"csc(") && !has(expression,"ln("))
        return part(low,high);
    Str singular=ask("singular("+expression+","+variable+")",true);
    if(interrupted) return {};
    if(!error.empty() || singular.empty() || singular.front()!='[') {
        error="无法确认奇点，请分段积分";return {};
    }
    Strings inside;
    for(auto& x:unlist(singular)) {
        if(!reusable(x) || token(x,"i")) continue;
        Str l="("+low+")",r="("+high+")",p="("+x+")";
        Str in=ask("evalb(("+l+"<"+p+" and "+p+"<"+r+") or ("+r+"<"+p+" and "+p+"<"+l+"))",true);
        if(in=="true" || in=="1") inside.push_back(x);
        if(!error.empty()) return {};
    }
    if(inside.empty()) return part(low,high);
    if(inside.size()>16) {error="区间内奇点太多，请分段计算";return {};}
    auto ordered=unlist(ask("sort("+list(inside)+")"));
    if(ordered.size()!=inside.size()) {error="无法排列区间内的奇点";return {};}
    Str reverse=ask("evalb(("+low+")>("+high+"))");
    if(reverse=="true" || reverse=="1") std::reverse(ordered.begin(),ordered.end());
    ordered.push_back(high);
    Str start=low;
    Strings pieces;
    for(auto& end:ordered) {
        Str term=part(start,end);
        if(!error.empty()) return {};
        if(!reusable(term)) {error="无法确认分段积分的收敛性";return {};}
        pieces.push_back("("+term+")");start=end;
    }
    return ask("normal("+join(pieces,"+")+")");
}
Result Engine::remember(const Str& input,int sign) {
    error.clear();interrupted=false;
    if(sign==0) {state.memory={"0","0","0"};return {state.memory,{},"存储器已清空"};}
    Result arg=run(input.empty()?"Ans":input,false);
    if(!arg) return arg;
    if(!reusable(arg.value.raw) || !reusable(state.memory.raw)) return {{},"无法存储此结果",{}};
    Str s=ask("normal(("+reuseNumber(state.memory.raw)+")"+(sign>0?"+":"-")+"("+reuseNumber(arg.value.raw)+"))");
    auto val=pair(s);
    if(!error.empty()) return {{},error,{}};
    state.memory=val;
    return {val,{},"存储器 M 已更新"};
}
} // namespace arc
