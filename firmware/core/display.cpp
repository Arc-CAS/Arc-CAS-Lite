#include "display.hpp"

namespace arc {
namespace {
int advance(int cp,int size,int font) {
    if(cp>=0x2e80) return size;
    if(font==Math || font==Italic) return (size*61+50)/100;
    if(cp>=128) return (size*78+50)/100;
    if(std::strchr("il. ,:;!|'",cp)) return (size*32+50)/100;
    if(std::strchr("WM@%",cp)) return (size*87+50)/100;
    return (size*61+50)/100;
}
}
int textWidth(const Str& s,int size,int font) {
    int width=0;
    for(int i=0;i<count(s);) width+=advance(rune(s,i),size,font);
    return width;
}
Str fitText(const Str& s,int width,int size,int font) {
    if(textWidth(s,size,font)<=width) return s;
    int x=0,last=0;
    for(int i=0;i<count(s);) {
        x+=advance(rune(s,i),size,font);
        if(x+size>width) break;
        last=i;
    }
    return s.substr(0,last)+"…";
}
void Surface::begin(int w,int h) {
    width=clamp(w,220,8192);height=clamp(h,124,4320);
    commands.clear();targets.clear();carets.clear();plotBox=editBox={};
    commands.reserve(192);targets.reserve(28);
    box({0,0,width,height},ink::paper);
}
void Surface::box(Rect r,Color color,int radius) {
    if(r.w>0 && r.h>0 && r.right()>0 && r.bottom()>0 && r.x<width && r.y<height)
        commands.push_back({Paint::Box,r,color,clamp(radius,0,std::min(r.w,r.h)/2),0,{}});
}
void Surface::line(int x,int y,int x2,int y2,Color color,int thickness) {
    commands.push_back({Paint::Line,{x,y,x2,y2},color,thickness,0,{}});
}
void Surface::text(int x,int cy,Str label,int size,Color color,int font,int maxWidth) {
    if(label.empty() || x>=width || cy<-size || cy>=height+size) return;
    if(maxWidth>0) label=fitText(label,maxWidth,size,font);
    int w=textWidth(label,size,font);
    if(x+w>0) commands.push_back({Paint::Text,{x,cy,w,size},color,0,font,std::move(label)});
}
void Surface::center(Rect r,const Str& label,int size,Color color,int font) {
    if(r.w<=0 || r.h<=0) return;
    auto s=fitText(label,r.w-2,size,font);
    text(r.cx()-textWidth(s,size,font)/2,r.cy(),s,size,color,font);
}
void Surface::endText(int right,int cy,const Str& label,int size,Color color,int font) {
    text(right-textWidth(label,size,font),cy,label,size,color,font);
}
void Surface::clip(Rect r) {commands.push_back({Paint::Clip,r,0,0,0,{}});}
void Surface::unclip() {commands.push_back({Paint::Unclip,{},0,0,0,{}});}
void Surface::dot(int x,int y,int radius,Color color){box({x-radius,y-radius,2*radius+1,2*radius+1},color,radius);}
void Surface::hit(Rect r,const Str& key,const Str& label,int state) {
    if(!key.empty() && r.w>0 && r.h>0) targets.push_back({r,key,label,uint8_t(state)});
}
void Surface::button(Rect r,const Str& label,const Str& key,Color bg,Color fg,int size,int radius) {
    box(r,bg,radius);center(r,label,size,fg,Bold);hit(r,key,label);
}
Str Surface::target(int x,int y)const {
    for(auto i=targets.rbegin();i!=targets.rend();++i) if(i->box.contains(x,y)) return i->key;
    return {};
}
Cursor Surface::nearest(int x,int y,const Path* restrict)const {
    Cursor best;int lowest=INT32_MAX;
    for(auto& c:carets) {
        if(restrict && c.cursor.path!=*restrict) continue;
        int dx=std::min(4000,std::abs(c.box.x-x)),dy=std::min(4000,std::abs(c.box.cy()-y));
        int score=dx*dx+dy*dy*2;
        if(score<=lowest) {best=c.cursor;lowest=score;}
    }
    return best;
}
void Surface::icon(const Str& type,int x,int y,int size,Color color) {
    int t=std::max(2,size/12);
    auto scale=[&](int a){return (a*size+12)/24;};
    auto path=[&](std::initializer_list<int> data) {
        auto it=data.begin();
        int a=*it++,b=*it++;
        while(it!=data.end()) {
            int u=*it++,v=*it++;
            line(x+scale(a),y+scale(b),x+scale(u),y+scale(v),color,t);
            a=u;b=v;
        }
    };
    if(type=="cas") {
        path({3,21,6,21,8,19,10,7,12,4,15,4});
        path({13,12,20,19});path({20,12,13,19});
    } else if(type=="graph") {
        path({3,3,3,21,22,21});path({2,16,6,15,9,10,12,5,15,4,18,6,20,11,22,14});
        dot(x+scale(15),y+scale(4),t,color);
    } else if(type=="statistics") {
        for(int i=0;i<3;++i) {
            int top=scale(i==0?11:i==1?4:8);
            box({x+scale(3+7*i),y+top,scale(4),scale(21)-top},color,2);
        }
    } else if(type=="settings") {
        for(int j=0;j<3;++j) {
            int v=scale(5+7*j),u=scale(j==1?16:8);
            line(x+scale(3),y+v,x+scale(21),y+v,color,t);
            dot(x+u,y+v,scale(2)+1,color);
        }
    } else if(type=="back") {path({10,5,3,12,10,19});path({4,12,21,12});}
    else if(type=="menu") path({3,10,12,3,21,10,21,21,15,21,15,14,9,14,9,21,3,21,3,10});
    else if(type=="collapse") {path({4,9,9,9,9,4});path({15,4,15,9,20,9});path({20,15,15,15,15,20});path({9,20,9,15,4,15});}
    else if(type=="tip") {path({8,16,5,11,5,7,8,4,12,3,16,4,19,7,19,11,16,16,8,16});path({9,20,15,20});}
    else if(type=="enter") path({21,5,21,14,4,14,10,8,4,14,10,20});
    else if(type=="more") path({9,6,15,12,9,18});
    else if(type=="history") {path({2,5,2,11,8,11});path({2,11,4,6,8,3,14,3,19,6,21,11,20,16,16,20,10,21,5,18});path({12,7,12,13,16,15});}
    else if(type=="expand") {path({3,10,3,4,9,4});path({15,4,21,4,21,10});path({21,14,21,20,15,20});path({9,20,3,20,3,14});}
    else if(type=="keyboard") {path({2,5,22,5,22,19,2,19,2,5});path({8,15,16,15}); for(int i=0;i<4;i++) dot(x+scale(6+4*i),y+scale(10),1,color);}
    else if(type=="check") path({3,12,10,18,21,5});
    else if(type=="brand") {path({2,15,5,14,10,5,13,3,15,4,15,17,17,20,20,19,22,15});path({3,20,12,13,20,11});}
}
} // namespace arc
