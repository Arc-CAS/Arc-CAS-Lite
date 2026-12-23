#pragma once
#include "base.hpp"

namespace arc {
struct Window {
    double left=-10,right=10,bottom=-6,top=6;
    bool valid()const;
    void change(double scale,double dx=0,double dy=0);
    Str bound(bool high)const;
};
struct Point {
    double x=0,y=0;
    Value horizontal,vertical;
};
struct Curve {
    Str input,code;
    Vec<double> y;
};
enum class Analysis { Zero,Stationary,Intersection,Area };
struct Graph {
    Window range;
    Vec<Curve> curves;
    Vec<Point> points;
    Result area;
    Str error;
    bool draw(Engine& cas,const Strings& functions,int intervals);
    bool analyze(Engine& cas,Analysis mode,int first,int second=-1);
    bool at(Engine& cas,int curve,int index,Point& point);
    bool fit();
};
bool sample(Engine& cas,const Str& code,const Window& range,int intervals,Vec<double>& data);
bool asReal(Engine& cas,const Str& raw,double& x);
bool axisCode(Engine& cas,Str source,Str& code);
} // namespace arc
