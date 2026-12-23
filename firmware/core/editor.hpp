#pragma once
#include "base.hpp"

namespace arc {
struct Template {const char* id; const char* label; const char* code; int slots;};
inline constexpr Template Templates[]={
    {"frac","分数","frac",2},{"sqrt","平方根","sqrt",1},{"power","任意次幂","power",2},
    {"definite","定积分","integrate",4},{"diff","求导","diff",2},{"limit","极限","limit",3},
    {"matrix","矩阵","matrix",4},{"indefinite","不定积分","integrate",2},{"higher","高阶导数","diff",3},
    {"partial","偏导数","partial",2},{"sum","求和","sum",4},{"prod","连乘","prod",4},
    {"mixed","带分数","mixed",3},{"cube","立方","power",2},{"cbrt","立方根","cbrt",1},
    {"root","任意次根","root",2},{"abs","绝对值","abs",1},{"inverse","倒数","power",2},
    {"factorial","阶乘","factorial",1},{"index","下标","index",2},{"log","任意底对数","log",2},
    {"piecewise","分段函数","piecewise",3},{"vector","向量","matrix",3},{"system","二元方程组","system",4}
};
const Template* templateById(const Str& id);
struct Part;
using Row = Vec<Part>;
using Path = Vec<int>;
struct Part {
    Str text; // a single glyph, an indivisible symbol, or a template name
    Vec<Row> slots;
    int cols=0;
    bool preset=false, typed=false;
    explicit Part(Str label="",int n=0):text(std::move(label)),slots(n){}
};
struct Cursor {
    Path path;
    int pos=0;
    bool operator==(const Cursor& other)const {return path==other.path && pos==other.pos;}
};
struct Draft : Cursor {Row row; int anchor=-1;};
struct EditState : Cursor {Str wire; int anchor=-1; bool linear=false;};
struct Editor : Draft {
    Vec<EditState> before,after;
    bool linear=false;
    Str error;
    Row& current();
    const Row& current()const;
    const Part* parent(int up=0)const;
    Str source(bool draft=true)const;
    Str selected()const;
    Str submit();
    Str label()const;
    bool empty()const {return row.empty();}
    bool selection()const {return anchor>=0 && anchor!=pos;}
    void load(const Str& text,bool record=true,bool highlight=false);
    void clear(bool record=true);
    void select();
    void locate(const Cursor& cursor,bool extend=false);
    bool move(const Str& key,bool extend=false);
    bool erase(bool forward=false);
    void paste(const Str& text);
    void type(const Str& text,bool physical=false);
    void insert(const Str& id,int rows=0,int cols=0,bool physical=false);
    void block(Part p,bool wrap=true);
    void insertTask(const Task& task,const Strings& args);
    bool matrix()const;
    void resize(int dr,int dc);
    void undo(bool redo=false);
    void switchMode(bool singleLine);
    EditState snapshot()const;
    bool restore(const EditState&);
    void save();
    bool valid(const Cursor&)const;
    void dropSelection();
    void splice(const Row& items);
    int operandStart()const;
};
Row readMath(const Str& s,bool linear=false);
Str writeMath(const Row& row,bool draft=true);
} // namespace arc
