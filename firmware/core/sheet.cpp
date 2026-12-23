#include "sheet.hpp"

namespace arc {
namespace {
int reference(const Str& id,int& col) {
    if(id.size()<2 || id[1]=='0') return -1;
    auto i=Str("XYFxyf").find(id.front());
    if(i==Str::npos) return -1;
    col=int(i%3);
    return natural(id.substr(1),9999,0)-1;
}
template<class F> Str references(const Str& source,F replace) {
    Str out;
    for(int i=0;i<count(source);) {
        if(alpha(source[i])) {
            int a=i; while(word(source[i])) ++i;
            Str id=source.substr(a,i-a);
            int c=0,r=reference(id,c);
            if(r>=0) out+=replace(r,c,id);
            else out+=id;
        } else out+=source[i++];
    }
    return out;
}
void makeRoom(Grid& g,int r) {
    if(r>=count(g.rows)) g.rows.resize(r+1);
}
bool emptyRow(const DataRow& row) {return row[0].empty() && row[1].empty() && row[2].empty();}
size_t usage(const Grid& g) {
    size_t n=g.rows.size()*sizeof(DataRow);
    for(auto& row:g.rows) for(auto& s:row) n+=s.size();
    return n;
}
}
Str address(int r,int c) {return Str(1,"XYF"[c])+number(r+1);}
Str Sheet::address()const {return arc::address(row,col);}
const Str& Sheet::source(int r,int c)const {
    static const Str empty;
    if(r<0 || r>=count(rows) || c<0 || c>2) return empty;
    return rows[r][c];
}
bool Sheet::commit(Grid next,bool record) {
    error.clear();
    if(count(next.rows)>MaxRows || next.row<0 || next.row>=MaxRows || next.col<0 || next.col>2) {
        error="工作表最多 160 行、3 列";return false;
    }
    while(!next.rows.empty() && emptyRow(next.rows.back())) next.rows.pop_back();
    size_t bytes=0;
    for(auto& r:next.rows) for(auto& cell:r) {
        if(cell.size()>512) {error="每格最多 512 字节";return false;}
        bytes+=cell.size()+1;
    }
    if(bytes>MaxCells) {error="工作表已满，请缩小范围";return false;}
    if(record) {
        size_t used=usage(*this);
        for(auto& state:undoStack) used+=usage(state);
        while(!undoStack.empty() && (undoStack.size()>=30 || used>512*1024)) {
            used-=usage(undoStack.front());undoStack.erase(undoStack.begin());
        }
        undoStack.push_back(*this);
    }
    static_cast<Grid&>(*this)=std::move(next);
    if(!frequency && col==2) col=1;
    values.clear();report={};return true;
}
bool Sheet::write(const Str& input,bool advance,bool right) {
    Grid next=*this;
    makeRoom(next,row);
    next.rows[row][col]=trim(input);
    if(advance) {
        if(right) {
            next.col=wrap(col+1,frequency?3:2);
            if(!next.col) next.row=std::min(row+1,MaxRows-1);
        } else next.row=std::min(row+1,MaxRows-1);
    }
    return commit(std::move(next));
}
bool Sheet::paste(const Str& data) {
    Str s=data;
    replaceAll(s,"\r\n","\n");replaceAll(s,"\r","\n");
    if(!s.empty() && s.back()=='\n') s.pop_back();
    auto lines=split(s,'\n');
    if(count(lines)+row>MaxRows) {error="粘贴超过 160 行";return false;}
    Grid next=*this;
    for(int r=0;r<count(lines);++r) {
        auto parts=split(lines[r],'\t');
        if(col+count(parts)>3) {error="每行最多 X、Y、F 三列";return false;}
        makeRoom(next,row+r);
        for(int c=0;c<count(parts);++c) next.rows[row+r][col+c]=trim(parts[c]);
        if(col+parts.size()==3) next.frequency=true;
    }
    return commit(std::move(next));
}
bool Sheet::edit(Engine& cas,const Str& action) {
    error.clear();
    if(action=="undo") {
        if(undoStack.empty()) {error="没有可撤销的表格操作";return false;}
        auto state=std::move(undoStack.back());undoStack.pop_back();return commit(std::move(state),false);
    }
    Grid next=*this;
    if(action=="example") {
        next={};next.rows={{"1","3",""},{"2","5",""},{"3","7",""},{"4","9",""}};
    } else if(action=="frequency") next.frequency=!frequency;
    else if(action=="clear") next={};
    else if(action=="column") for(auto& r:next.rows) r[col].clear();
    else if(action=="fill") {
        if(source(row,col).empty()) {error="请先选中要填充的公式";return false;}
        if(row+1>=count(rows)) {error="下方没有数据行";return false;}
        for(int i=row+1;i<count(rows);++i)
            next.rows[i][col]=references(source(row,col),[&](int r,int c,const Str&){
                return arc::address(r+i-row,c);
            });
    } else {
        Vec<int> order,blank;
        if(action=="insert" || action=="remove") {
            if(action=="insert" && (count(rows)>=MaxRows || row>count(rows))) {error="无法在此处插行";return false;}
            if(action=="remove" && row>=count(rows)) {error="该行为空";return false;}
            for(int r=0;r<count(rows);++r) {
                if(r==row) {if(action=="insert") order.push_back(-1);else continue;}
                order.push_back(r);
            }
        } else if(action=="ascending" || action=="descending") {
            recalc(cas);
            Strings pairs;
            for(int r=0;r<count(rows);++r) {
                if(source(r,col).empty()) {blank.push_back(r);continue;}
                auto& cell=values[r][col];
                if(!cell.error.empty()) {error=arc::address(r,col)+"  "+cell.error;return false;}
                auto v=cell.value.raw;
                pairs.push_back("["+(action=="descending"?Str("-(")+v+")":v)+","+number(r)+"]");
            }
            if(pairs.empty()) {error="请先输入数据";return false;}
            cas.error.clear();
            auto sorted=unlist(cas.ask("sort("+list(pairs)+")"));
            for(auto& item:sorted) {
                auto p=unlist(item);
                int i=p.size()==2?natural(p[1],count(rows)-1):-1;
                if(i<0) {error="无法确定排序顺序";return false;}
                order.push_back(i);
            }
            if(order.size()!=pairs.size()) {error="无法完成排序";return false;}
            order.insert(order.end(),blank.begin(),blank.end());
        } else {error="未知表格操作";return false;}
        Vec<int> mapping(rows.size(),-1);
        for(int i=0;i<count(order);++i) if(order[i]>=0) mapping[order[i]]=i;
        next.rows.clear();
        for(int i:order) {
            DataRow data;
            if(i>=0) for(int j=0;j<3;++j) data[j]=references(rows[i][j],[&](int r,int c,const Str& id){
                if(r>=count(mapping)) return id;
                return mapping[r]<0?Str("#REF"):arc::address(mapping[r],c);
            });
            next.rows.push_back(std::move(data));
        }
    }
    return commit(std::move(next));
}

Cell* Sheet::resolve(Engine& cas,int r,int c,int depth) {
    if(r<0 || r>=count(rows) || rows[r][c].empty()) return nullptr;
    auto& cell=values[r][c];
    if(cell.status==2) return &cell;
    if(cell.status==1 || depth>48) {
        cell.error=cell.status==1?"检测到循环引用":"引用层数过多";return &cell;
    }
    cell.status=1;
    Str text=rows[r][c];
    if(text.front()=='=') text=trim(text.substr(1));
    Vec<Binding> refs;
    references(text,[&](int rr,int cc,const Str& id) {
        if(!cell.error.empty()) return id;
        auto* other=resolve(cas,rr,cc,depth+1);
        if(!other) cell.error="引用了空单元格 "+id;
        else if(!other->error.empty()) cell.error=other->error;
        else refs.push_back({id,{},other->value});
        return id;
    });
    cas.error.clear();
    if(cell.error.empty()) {
        Str code=cas.compile(text,{},&refs);
        Str raw=cas.ask(code);
        double x;
        if(!cas.error.empty()) cell.error=cas.error;
        else if(!asReal(cas,raw,x)) cell.error="需要有限实数";
        else if(c==2 && natural(raw,MaxSeries)<1) cell.error="频数须为正整数";
        else {
            cell.value=cas.pair(raw);
            if(!cas.error.empty()) cell.error=cas.error;
        }
    }
    cell.status=2;
    return &cell;
}
bool Sheet::recalc(Engine& cas) {
    error.clear();cas.error.clear();cas.interrupted=false;
    values.clear();values.resize(rows.size());
    for(int r=0;r<count(rows);++r) for(int c=0;c<(frequency?3:2);++c) {
        if(cas.stopped()) {error=cas.error;return false;}
        resolve(cas,r,c,0);
    }
    cas.error.clear();
    return true;
}
} // namespace arc
