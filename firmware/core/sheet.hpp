#pragma once
#include "graph.hpp"

namespace arc {
using DataRow=std::array<Str,3>;
struct Grid {
    Vec<DataRow> rows;
    int row=0,col=0;
    bool frequency=false;
};
struct Cell {
    Value value;
    Str error;
    unsigned char status=0;
};
struct Metric {Str label; Value value;};
struct Report {
    Str title,formula;
    Vec<Metric> metrics;
    Vec<double> x,y,box,fit;
    Window range;
    bool one=false;
};
struct Sheet:Grid {
    Vec<std::array<Cell,3>> values;
    Vec<Grid> undoStack;
    Report report;
    Str error;
    bool commit(Grid next,bool record=true);
    bool write(const Str& source,bool advance=true,bool right=false);
    bool paste(const Str& data);
    bool edit(Engine& cas,const Str& action);
    bool recalc(Engine& cas);
    bool analyze(Engine& cas,int task); // 0 X, 1 Y, 2 paired, 3..9 regressions
    Cell* resolve(Engine& cas,int r,int c,int depth);
    const Str& source(int r,int c)const;
    Str address()const;
};
Str address(int row,int col);
} // namespace arc
