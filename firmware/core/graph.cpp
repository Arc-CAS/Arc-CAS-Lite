#include "graph.hpp"

namespace arc {
bool Window::valid()const {
    return std::isfinite(left) && std::isfinite(right) && std::isfinite(top) && std::isfinite(bottom)
        && std::max({std::abs(left),std::abs(right),std::abs(top),std::abs(bottom)})<=1e9
        && right-left>=1e-8 && top-bottom>=1e-8;
}
Str Window::bound(bool high)const {
    Str value=decimal(high?right:left,15);
    bool minus=value[0]=='-';
    Str code;
    numberLiteral(minus?value.substr(1):value,code);
    return minus?"(-"+code+")":code;
}
void Window::change(double scale,double dx,double dy) {
    double w=right-left,h=top-bottom,cx=left+w*(.5+dx),cy=bottom+h*(.5+dy);
    Window next{cx-w*scale/2,cx+w*scale/2,cy-h*scale/2,cy+h*scale/2};
    if(next.valid()) *this=next;
}
bool asReal(Engine& cas,const Str& raw,double& x) {
    if(real(raw,x)) return true;
    if(!reusable(raw) || has(raw,"arcv") || has(raw,"[") || has(raw,"infinity")) return false;
    Str n=cas.ask("evalf("+raw+",15)",true);
    return real(n,x);
}
bool axisCode(Engine& cas,Str source,Str& code) {
    source=trim(source);
    if(starts(source,"y=") || starts(source,"Y=")) source.erase(0,2);
    for(int i=0;i<count(source);++i)
        if(source[i]=='X' && (i==0 || !alpha(source[i-1])) && !word(source[i+1])) source[i]='x';
    code=renamed(cas.compile(source,{"x"}),"arcvx","arcaxis");
    if(!cas.error.empty()) return false;
    if(has(code,"=") && !has(code,"piecewise(")) {cas.error="请输入关于 x 的函数，如 x^2";return false;}
    if(has(code,"[") && !has(code,"subst(")) {cas.error="图形需要单个实值函数";return false;}
    return true;
}
bool sample(Engine& cas,const Str& code,const Window& w,int intervals,Vec<double>& data) {
    if(!w.valid() || intervals<2 || intervals>1800 || code.empty()) {cas.error="请检查采样范围";return false;}
    // Giac creates the grid and evaluates each point. Only finite real readings
    // are eligible for projection. Complex values and poles become gaps.
    Str grid="linspace(evalf("+w.bound(false)+"),evalf("+w.bound(true)+"),"+number(intervals+1)+")";
    Str answer=cas.ask("map("+grid+",arcaxis->evalf("+code+"))",true);
    if(!cas.error.empty()) return false;
    auto values=unlist(answer);
    if(count(values)!=intervals+1) {cas.error="无法采样，请检查函数和定义域";return false;}
    data.clear();data.reserve(values.size());
    bool finite=false;
    for(auto& text:values) {
        double n;
        if(real(trim(text),n)) {data.push_back(n);finite=true;}
        else data.push_back(NAN);
    }
    if(!finite) cas.error="当前窗口没有实值，请检查变量和定义域";
    return finite;
}
bool Graph::draw(Engine& cas,const Strings& functions,int intervals) {
    error.clear();cas.error.clear();cas.interrupted=false;
    if(functions.empty() || functions.size()>4) {error="可绘制 1–4 条曲线";return false;}
    Vec<Curve> result;
    for(auto& input:functions) {
        Curve c; c.input=input;
        if(!axisCode(cas,c.input,c.code) || !sample(cas,c.code,range,intervals,c.y)) {
            error="Y"+number(count(result)+1)+"  "+cas.error;return false;
        }
        result.push_back(std::move(c));
    }
    curves=std::move(result);points.clear();area={};
    return true;
}
bool Graph::fit() {
    double lo=INFINITY,hi=-INFINITY;
    for(auto& c:curves) for(double y:c.y) if(std::isfinite(y)){lo=std::min(lo,y);hi=std::max(hi,y);}
    double margin=hi>lo?(hi-lo)*.08:1;
    auto next=range;
    next.bottom=lo-margin; next.top=hi+margin;
    if(!next.valid()) return false;
    range=next;return true;
}
bool Graph::at(Engine& cas,int curve,int index,Point& p) {
    error.clear();cas.error.clear();cas.interrupted=false;
    if(curve<0 || curve>=count(curves) || index<0 || index>=count(curves[curve].y)) {
        error="坐标超出范围";return false;
    }
    auto& c=curves[curve];
    Str left=range.bound(false);
    Str x=cas.ask(left+"+("+range.bound(true)+"-("+left+"))*"+number(index)+"/"+number(count(c.y)-1));
    if(!std::isfinite(c.y[index])) {error="此处无实数坐标";return false;}
    Str y=cas.ask("((arcaxis)->"+c.code+")("+x+")");
    if(!asReal(cas,x,p.x) || !asReal(cas,y,p.y)) {error="此处无实数坐标";return false;}
    p.horizontal=cas.pair(x);p.vertical=cas.pair(y);
    error=cas.error;
    return error.empty();
}
bool Graph::analyze(Engine& cas,Analysis mode,int first,int second) {
    error.clear();cas.error.clear();cas.interrupted=false;points.clear();area={};
    if(first<0 || first>=count(curves) || (mode==Analysis::Intersection &&
       (second<0 || second>=count(curves) || second==first))) {error="请选择两条不同的曲线";return false;}
    Str fn=curves[first].code, target=fn;
    if(mode==Analysis::Area) {
        Str s=cas.integral(fn,"arcaxis",range.bound(false),range.bound(true));
        double n;
        if(!asReal(cas,s,n)) {error="区间内积分不存在或未能求得实值";return false;}
        area.value=cas.pair(s); error=cas.error;return error.empty();
    }
    if(mode==Analysis::Stationary) target="diff("+fn+",arcaxis)";
    if(mode==Analysis::Intersection) target="(("+fn+")-("+curves[second].code+"))";
    Str reduced=cas.ask("simplify("+target+")");
    if(reduced=="0") {error=mode==Analysis::Intersection?"两式重合，请核对公共定义域":"在定义域内恒为零";return false;}
    if(cas.interrupted) {error=cas.error;return false;}
    cas.error.clear();
    auto candidates=[&](const Str& cmd,bool estimate) {
        Str answer=cas.ask(cmd,true);
        if(cas.interrupted) return;
        cas.error.clear();
        for(auto& candidate:unlist(answer)) {
            if(cas.stopped() || points.size()>=64) return;
            Str x=trim(candidate);
            if(!reusable(x)) continue;
            Point p;
            if(!asReal(cas,x,p.x) || p.x<range.left-1e-10 || p.x>range.right+1e-10) {cas.error.clear();continue;}
            bool duplicate=false;
            for(auto& pt:points) if(std::abs(p.x-pt.x)<=1e-9*std::max(1.0,std::abs(p.x))) {duplicate=true;break;}
            if(duplicate) continue;
            // Validate against the original expression at each root. In
            // particular, a sign change across a vertical asymptote is no root.
            Str residual=cas.ask("evalf(subst("+target+",arcaxis,"+x+"),15)",true);
            double distance;
            if(!real(residual,distance) || std::abs(distance)>1e-7) {cas.error.clear();continue;}
            Str y=cas.ask("((arcaxis)->"+fn+")("+x+")",true);
            if(!asReal(cas,y,p.y)) {cas.error.clear();continue;}
            if(mode==Analysis::Intersection) {
                double y2;
                if(!asReal(cas,cas.ask("((arcaxis)->"+curves[second].code+")("+x+")",true),y2)
                    || std::abs(y2-p.y)>1e-7) {cas.error.clear();continue;}
            }
            p.horizontal=cas.pair(x,estimate);
            p.vertical=cas.pair(y,p.horizontal.numeric);
            if(cas.error.empty()) points.push_back(std::move(p));else cas.error.clear();
        }
    };
    candidates("solve("+target+"=0,arcaxis)",false);
    if(!cas.interrupted) candidates("fsolve("+target+"=0,arcaxis="+range.bound(false)+".."+range.bound(true)+")",true);
    if(cas.interrupted) {error="已停止计算";return false;}
    std::sort(points.begin(),points.end(),[](auto& a,auto& b){return a.x<b.x;});
    if(points.empty()) error="窗口内未找到通过检验的点，可调整范围";
    return !points.empty();
}
} // namespace arc
