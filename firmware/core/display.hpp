#pragma once
#include "editor.hpp"

namespace arc {
using Color=uint32_t;
namespace ink {
constexpr Color paper=0xf7f8fe,white=0xffffff,nav=0xeceefa,text=0x202943,dim=0x596887,soft=0x7886a2;
constexpr Color hint=0x70798b;
constexpr Color stroke=0xdde2f1,grid=0xe8ecf5,accent=0x5644cf,dark=0x3e30a8,tint=0xe7e4ff,focus=0xdad7ff;
constexpr Color bar=0xf0f2fb,field=0xeeedfc,outline=0xaba2eb,selected=0xe6e3ff;
constexpr Color green=0x00796d,mint=0xd5f5ec,red=0xb53346,pink=0xffe6eb,orange=0xaa5412,peach=0xffebd5;
constexpr Color blue=0x1660b8,sky=0xdaecff,slate=0x3d4d70;
constexpr Color palette[]={accent,green,red,blue};
}
struct Rect {
    int x,y,w,h;
    int right()const {return x+w;}
    int bottom()const {return y+h;}
    int cx()const {return x+w/2;}
    int cy()const {return y+h/2;}
    bool contains(int px,int py)const {return px>=x && px<right() && py>=y && py<bottom();}
    Rect inset(int i)const {return {x+i,y+i,w-2*i,h-2*i};}
};
enum class Paint:uint8_t { Box,Line,Text,Clip,Unclip };
enum Font { Regular=0,Bold=1,Math=2,Italic=3 };
struct Brush {
    Paint type;
    Rect box;
    Color ink;
    int radius;
    int font;
    Str text;
};
struct Target {
    Rect box;
    Str key,label;
    uint8_t state=0; // bit 0 current keyboard focus, bit 1 applied option
};
struct Caret {Rect box;Cursor cursor;};
struct MathBox {
    int w=0,u=0,d=0;
    Vec<Brush> marks;
    int height()const {return u+d;}
};
// Display-only projections. Never submit these strings or rows to the CAS.
int constantBase(const Constant& value);
Str displayValue(const Value& value,bool approximate);
Str mathSummary(const Str& source);
Row resultRow(const Value& value,bool approximate);
MathBox composeMath(const Row&,int size,Color color);
int editorHeight(const Editor& e,int size);
struct Surface {
    int width=320,height=240;
    bool fractional=false;
    Vec<Brush> commands;
    Vec<Target> targets;
    Vec<Caret> carets;
    Rect editBox{},plotBox{};
    void begin(int w,int h);
    void box(Rect r,Color color,int radius=0);
    void line(int x,int y,int x2,int y2,Color color,int thickness=1);
    void text(int x,int cy,Str label,int size,Color color=ink::text,int font=Regular,int maxWidth=0);
    void center(Rect rect,const Str& label,int size,Color color=ink::text,int font=Regular);
    void endText(int right,int cy,const Str& label,int size,Color color=ink::text,int font=Regular);
    void clip(Rect r);
    void unclip();
    void dot(int x,int y,int radius,Color color);
    void hit(Rect r,const Str& key,const Str& label,int state=0);
    void button(Rect r,const Str& label,const Str& key,Color bg=ink::nav,Color fg=ink::text,int size=13,int radius=8);
    Str target(int x,int y)const;
    Cursor nearest(int x,int y,const Path* restrict=nullptr)const;
    void icon(const Str& type,int x,int y,int size,Color color);
    void formula(Rect r,const Editor& e,int size=17,const Str& hint={});
    void drawMath(Rect r,const MathBox& layout,int scroll=0,bool right=false);
    int expression(Rect r,const Row& row,int size,Color color,int scroll=0,bool right=false);
};
int textWidth(const Str& s,int size,int font=Regular);
Str fitText(const Str& s,int width,int size,int font=Regular);
} // namespace arc
