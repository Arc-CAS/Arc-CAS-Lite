#include "sheet.hpp"

namespace arc {
namespace {
// Use Giac's own sequence, flatten and order statistics. Do not accumulate
// floating-point sums or implement a second regression solver in the UI.
Str observations(const Strings& values,const Strings& weights) {
    if(weights.empty()) return list(values);
    Strings pairs;
    for(int i=0;i<count(values);++i) pairs.push_back("["+values[i]+","+weights[i]+"]");
    return "flatten(map("+list(pairs)+",arcz->seq(arcz[0],arck,1,arcz[1])))";
}
bool bounds(const Vec<double>& data,double& a,double& b) {
    if(data.empty()) return false;
    auto ends=std::minmax_element(data.begin(),data.end());
    double pad=(*ends.second-*ends.first)*.12;
    if(pad<=0) pad=1;
    a=*ends.first-pad;b=*ends.second+pad;
    return std::isfinite(a) && std::isfinite(b);
}
struct Metrics {
    Engine& cas;
    Report& report;
    bool add(const Str& label,const Str& code,bool numeric=false,bool optional=false) {
        if(cas.stopped() || !cas.error.empty()) return false;
        if(code.empty()) {report.metrics.push_back({label,{"","—",""}});return true;}
        Str result=cas.ask(code,optional);
        if(optional && (result=="undef" || has(result,"infinity"))) return add(label,{});
        if(!cas.error.empty()) return false;
        auto pair=cas.pair(result,numeric);
        if(cas.error.empty()) report.metrics.push_back({label,std::move(pair)});
        return cas.error.empty();
    }
    void basic(const Str& s,const Str& n,const Str& suffix,bool sample) {
        add("平均值"+suffix,"normal(mean("+s+"))");
        add("总和"+suffix,"normal(sum("+s+"))");
        add("平方和"+suffix,"normal(sum(("+s+").^2))");
        add("总体方差"+suffix,"normal(variance("+s+"))");
        add("总体标准差"+suffix,"normal(stddev("+s+"))");
        add("样本方差"+suffix,sample?"normal(variance("+s+")*"+n+"/("+n+"-1))":"");
        add("样本标准差"+suffix,sample?"normal(stddevp("+s+"))":"");
    }
};
}

bool Sheet::analyze(Engine& cas,int task) {
    if(!recalc(cas)) return false;
    report={};
    if(task<0 || task>9) {error="未知统计任务";return false;}
    Report out;out.one=task<2;
    Strings xs,ys,weights;
    int total=0,model=task-3;
    auto fail=[&](const Str& s){error=s;return false;};
    auto data=[&](int r,int c,Strings& items,Vec<double>& numbers) {
        Str id=arc::address(r,c);
        if(rows[r][c].empty()) return fail("请填写 "+id);
        auto& cell=values[r][c];
        if(!cell.error.empty()) return fail(id+"  "+cell.error);
        double value;
        if(!asReal(cas,cell.value.raw,value)) return fail(id+"  需要实数");
        if((c==0 && (model==3 || model==5) && value<=0) || (c==1 && (model==4 || model==5) && value<=0))
            return fail(id+"  此模型要求正数");
        if(c==0 && model==6 && value==0) return fail(id+"  反比回归不接受零");
        items.push_back(cell.value.numeric?reuseNumber(cell.value.raw):cell.value.raw);
        numbers.push_back(value);return true;
    };
    for(int r=0;r<count(rows);++r) {
        if(out.one?rows[r][task].empty():rows[r][0].empty() && rows[r][1].empty()) continue;
        if(out.one) {if(!data(r,task,xs,out.x)) return false;}
        else if(!data(r,0,xs,out.x) || !data(r,1,ys,out.y)) return false;
        int f=1;
        if(frequency) {
            if(!rows[r][2].empty()) {
                auto& cell=values[r][2];
                if(!cell.error.empty()) return fail(arc::address(r,2)+"  "+cell.error);
                f=natural(cell.value.raw,MaxSeries);
                if(f<1) return fail("频数须为正整数");
            }
            weights.push_back(number(f));
        }
        total+=f;
        if(total>MaxSeries) return fail("总频数不能超过 10000");
    }
    if(!total) return fail("请先在表格中输入数据");
    Str x=observations(xs,weights),y=out.one?"":observations(ys,weights),n=number(total);
    Metrics stats{cas,out};
    stats.add("样本数 n","size("+x+")");
    if(out.one) {
        out.title=task==0?"单变量统计 · X":"单变量统计 · Y";
        stats.basic(x,n,"",total>1);
        Str half="iquo("+n+",2)";
        Str lower=total>1?"sort("+x+")[0..("+half+"-1)]":x;
        Str upper=total>1?"sort("+x+")[("+n+"-"+half+")..("+n+"-1)]":x;
        stats.add("最小值","min("+x+")");
        stats.add("下四分位 Q1",midExpression(lower));
        stats.add("中位数",midExpression(x));
        stats.add("上四分位 Q3",midExpression(upper));
        stats.add("最大值","max("+x+")");
        if(cas.error.empty()) for(int i=count(out.metrics)-5;i<count(out.metrics);++i) {
            double q;
            if(!asReal(cas,out.metrics[i].value.raw,q)) return fail("无法计算四分位数");
            out.box.push_back(q);
        }
    } else {
        out.title=model<0?"双变量统计":Models[model];
        Str xy=x+","+y;
        if(model<0) {
            stats.add("相关系数 r","normal(correlation("+xy+"))",false,true);
            stats.add("总体协方差","normal(covariance("+xy+"))");
            stats.add("样本协方差",total>1?"normal(covariance("+xy+")*"+n+"/("+n+"-1))":"");
            stats.add("乘积和 Σxy","normal(sum(("+x+").*("+y+")))");
            stats.basic(x,n," X",total>1);stats.basic(y,n," Y",total>1);
        } else {
            int order=model==1?2:model==2?3:1;
            if(count(xs)<order+1) return fail("该模型需要更多不同的 X 值");
            Str u=x,v=y;
            if(model==3 || model==5) u="ln("+x+")";
            if(model==4 || model==5) v="ln("+y+")";
            if(model==6) u="map("+x+",arct->1/arct)";
            bool transformed=model>=3 && model<=5;
            Str coeff;
            if(order>1) coeff="polynomial_regression("+xy+","+number(order)+")";
            else coeff="[linear_regression("+u+","+v+")]";
            coeff=cas.ask(transformed?"evalf("+coeff+","+number(cas.opts.precision)+")":"normal("+coeff+")");
            auto coefficients=unlist(coeff);
            if(count(coefficients)!=order+1 || !cas.error.empty()) return fail("拟合失败，请检查 X 的取值");
            std::reverse(coefficients.begin(),coefficients.end());
            for(int i=0;i<count(coefficients);++i) {
                double check;
                Str val=coefficients[i];
                if(!asReal(cas,val,check)) return fail("拟合不唯一，请补充不同的 X 值");
                if(!i && (model==4 || model==5)) val="exp("+val+")";
                if(transformed) val="evalf("+val+","+number(cas.opts.precision)+")";
                if(!stats.add(Str(1,"abcd"[i]),val,transformed)) return fail(cas.error);
            }
            Str a="("+out.metrics[1].value.raw+")";
            Str b="("+out.metrics[2].value.raw+")";
            if(model<=2) out.formula="horner("+coeff+",arcaxis)";
            if(model==3) out.formula=a+"+"+b+"*ln(arcaxis)";
            if(model==4) out.formula=a+"*exp("+b+"*arcaxis)";
            if(model==5) out.formula=a+"*arcaxis^"+b;
            if(model==6) out.formula=a+"+"+b+"/arcaxis";
            if(order==1) {
                Str corr="correlation("+u+","+v+")";
                if(transformed) corr="evalf("+corr+","+number(cas.opts.digits)+")";
                stats.add("相关系数 r","normal("+corr+")",transformed,true);
                stats.add("决定系数 R²","normal(("+corr+")^2)",transformed,true);
            } else {
                Str predicted="map("+x+",arcaxis->"+out.formula+")";
                stats.add("决定系数 R²","normal(1-sum((("+y+")-("+predicted+")).^2)/("+n+"*variance("+y+")))",false,true);
            }
        }
    }
    if(!cas.error.empty()) return fail(cas.error);
    bounds(out.x,out.range.left,out.range.right);
    if(!out.one) bounds(out.y,out.range.bottom,out.range.top);
    if(!out.formula.empty() && out.range.valid()) {
        sample(cas,out.formula,out.range,180,out.fit);
        if(cas.interrupted) return fail(cas.error);
        cas.error.clear();
    }
    report=std::move(out);
    return true;
}
} // namespace arc
