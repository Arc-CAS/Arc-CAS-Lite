#include "display.hpp"

namespace arc {
namespace {
struct Layout : MathBox {
    Vec<Caret> carets;
    void put(Layout& box,int x,int y) {
        for(auto& m:box.marks) {
            m.box.x+=x;m.box.y+=y;
            if(m.type==Paint::Line) {m.box.w+=x;m.box.h+=y;}
            marks.push_back(std::move(m));
        }
        for(auto& c:box.carets) {
            c.box.x+=x;c.box.y+=y;
            carets.push_back(std::move(c));
        }
        w=std::max(w,x+box.w);u=std::max(u,box.u-y);d=std::max(d,box.d+y);
    }
    void add(Layout& b,int gap=0) {put(b,w+gap,0);}
    void line(int x,int y,int x2,int y2,Color color,int size=1) {
        marks.push_back({Paint::Line,{x,y,x2,y2},color,size,0,{}});
    }
    void label(const Str& s,int size,Color color,int font=Math,int gap=0) {
        int a=textWidth(s,size,font);
        marks.push_back({Paint::Text,{w+gap,0,a,size},color,0,font,s});
        int half=(size*60+50)/100;
        w+=gap+a;u=std::max(u,half);d=std::max(d,half);
    }
    void bars(int x,int top,int bottom,bool left,Color color,bool square=false) {
        int f=left?1:-1;
        if(square) {
            line(x,top,x+f*4,top,color);line(x,top,x,bottom,color);line(x,bottom,x+f*4,bottom,color);
        } else {
            int k=std::min(5,(bottom-top)/3);
            line(x+4*f,top,x+f,top+k,color);
            line(x+f,top+k,x,top+k+3,color);
            line(x,top+k+3,x,bottom-k-3,color);
            line(x,bottom-k-3,x+f,bottom-k,color);line(x+f,bottom-k,x+4*f,bottom,color);
        }
    }
};
struct Composer {
    Color color;
    const Editor* editor;
    Path path;
    Layout row(const Row& seq,int size) {
        Layout out;
        out.u=out.d=(size*60+50)/100;
        bool active=editor && path==editor->path;
        auto cursor=[&](int i) {
            int half=(size*58+50)/100;
            if(editor) out.carets.push_back({{out.w,-half,2,2*half},{path,i}});
        };
        if(seq.empty()) {
            int a=std::max(8,size*2/3);
            Color fg=active?ink::accent:ink::soft;
            out.w=a+4;
            int y=std::max(5,(size*48+50)/100);
            out.marks.push_back({Paint::Box,{2,-y,a,2*y},active?ink::focus:ink::nav,2,0,{}});
            out.line(2,-y,a+2,-y,fg);out.line(2,y,a+2,y,fg);
            out.line(2,-y,2,y,fg);out.line(a+2,-y,a+2,y,fg);
            out.w=2;cursor(0);out.w=a+5;
            return out;
        }
        for(int i=0;i<count(seq);++i) {
            cursor(i);
            path.push_back(i);
            auto element=part(seq[i],size);
            path.pop_back();
            if(active && editor->selection() && i>=std::min(editor->pos,editor->anchor)
                && i<std::max(editor->pos,editor->anchor))
                out.marks.push_back({Paint::Box,{out.w,-element.u,element.w,element.height()},ink::focus,2,0,{}});
            out.add(element);
        }
        cursor(count(seq));
        return out;
    }
    Layout part(const Part& p,int s) {
        Layout out;
        Str k=p.text;
        if(p.slots.empty()) {
            int font=Math;
            Color fg=color;
            if(k=="*") k="×";
            if(k=="-") k="−";
            if(k=="pi") k="π";
            if(k=="inf" || k=="infinity") k="∞";
            if(starts(k,"phys(") && k.size()>6) {
                auto c=constant(k.substr(5,k.size()-6));
                if(c) {k=c->symbol;fg=ink::green;}
            }
            if(k.size()==1 && alpha(k[0])) font=Italic;
            int gap=oneOf(k,"+ − = < > ×")?2:0;
            out.label(k,s,fg,font,gap);out.w+=gap;
            return out;
        }
        int n=count(p.slots);
        bool ratio=(k=="frac" && n==2) || (k=="mixed" && n==3);
        bool radical=(oneOf(k,"sqrt cbrt") && n==1) || (k=="root" && n==2);
        bool power=(k=="power" || k=="index") && n==2;
        bool integral=oneOf(k,"integrate int integral") && (n==2 || n==4);
        bool series=oneOf(k,"sum prod product") && n==4;
        bool derivative=oneOf(k,"diff partial derivative") && (n==2 || n==3);
        bool limit=k=="limit" && n==3;
        bool piecewise=k=="piecewise" && n==3,system=k=="system" && n==4;
        bool log=k=="log" && n==2;
        // All operator boxes share a math axis. Shrink scripts, never the
        // main operand or the differential, and keep a readable minimum.
        int small=std::max(11,(s*78+50)/100);
        int tiny=std::max(11,(s*68+50)/100);
        Vec<Layout> children;
        children.reserve(n);
        for(int i=0;i<n;++i) {
            int size=s;
            if((power && i==1) || (derivative && i==1)) size=small;
            if((radical && i==1) || (integral && i>1) || (derivative && i==2) ||
               (limit && i>0) || (series && i>0) || (log && i==1)) size=tiny;
            if(ratio && (k=="frac" || i>0)) size=k=="mixed"?small:std::max(12,(s*92+50)/100);
            if(p.cols || piecewise || system) size=std::max(12,(s*90+50)/100);
            path.push_back(i);
            children.push_back(row(p.slots[i],size));
            path.pop_back();
        }
        auto& a=children;
        auto bracket=[&](Layout& r){
            out.bars(out.w+1,-r.u,r.d,true,color);out.add(r,8);
            out.bars(out.w+7,-r.u,r.d,false,color);out.w+=9;
        };
        if(ratio) {
            int i=k=="mixed"?1:0;
            if(i) {out.add(a[0]);out.w+=2;}
            int start=out.w+2,width=std::max(a[i].w,a[i+1].w)+6;
            int gap=std::max(2,(s+5)/9);
            out.put(a[i],start+(width-a[i].w)/2,-a[i].d-gap);
            out.put(a[i+1],start+(width-a[i+1].w)/2,a[i+1].u+gap);
            out.line(start,0,start+width,0,color,s>=20?2:1);out.w=start+width+2;
        } else if(power) {
            out.add(a[0]);
            int baseline=k=="power"?-a[0].u/2-a[1].d:a[0].d/2+a[1].u;
            out.put(a[1],out.w+1,baseline);
            ++out.w;
        } else if(radical) {
            if(k=="cbrt") {Layout idx;idx.label("3",small,color);out.put(idx,0,-s/2);}
            else if(n==2) out.put(a[1],0,-s/2);
            int x=std::max(0,out.w-3),top=-a[0].u-2;
            out.line(x,0,x+3,-2,color);out.line(x+3,-2,x+7,a[0].d-1,color,2);
            out.line(x+7,a[0].d-1,x+12,top,color);
            out.put(a[0],x+14,0);out.w+=2;
            out.line(x+12,top,out.w,top,color);out.u=std::max(out.u,-top+1);out.w+=2;
        } else if(p.cols>0 && n%p.cols==0) {
            int rows=n/p.cols;
            Vec<int> widths(p.cols),up(rows),down(rows);
            for(int i=0;i<n;++i) {
                int c=i%p.cols,r=i/p.cols;
                widths[c]=std::max(widths[c],a[i].w);
                up[r]=std::max(up[r],a[i].u);down[r]=std::max(down[r],a[i].d);
            }
            int h=-4;
            for(int j=0;j<rows;++j) h+=up[j]+down[j]+4;
            int y=-h/2;
            for(int j=0;j<rows;++j) {
                int x=8;
                for(int c=0;c<p.cols;++c) {
                    auto& cell=a[j*p.cols+c];
                    out.put(cell,x+(widths[c]-cell.w)/2,y+up[j]);x+=widths[c]+8;
                }
                y+=up[j]+down[j]+4;
            }
            out.bars(1,-out.u,out.d,true,color,true);
            out.bars(out.w+5,-out.u,out.d,false,color,true);out.w+=8;
        } else if(integral || series || limit) {
            Layout op,lower;
            if(integral) {
                // Vector integral stretched to the integrand, with independent
                // upper and lower rows. The narrow hooks never touch the limits.
                int height=std::max(2*s,a[0].height()+s/2);
                int y=height/2,wide=std::max(12,(s*84+50)/100),center=wide/2;
                int pen=s>=15?2:1;
                op.u=op.d=y;op.w=wide;
                op.line(wide-2,-y+3,wide-4,-y+1,color,pen);
                op.line(wide-4,-y+1,center+3,-y+2,color,pen);
                op.line(center+3,-y+2,center+2,-y+5,color,pen);
                op.line(center+2,-y+5,center-2,y-5,color,pen);
                op.line(center-2,y-5,center-3,y-2,color,pen);
                op.line(center-3,y-2,2,y-1,color,pen);
                op.line(2,y-1,0,y-3,color,pen);
            } else if(series) {
                op.label(k=="sum"?"∑":"∏",s*136/100,color,Regular);
                op.w=std::max(op.w,s+1);
            } else op.label("lim",s,color,Math);
            if(series || limit) {
                lower.add(a[1]);lower.label(limit?"→":"=",tiny,color,Math,1);lower.add(a[2],1);
            } else if(n==4) lower.add(a[2]);
            int width=std::max(op.w,lower.w);
            if(n==4) width=std::max(width,a[3].w);
            int shift=integral && n==4?std::max(2,s/6):0;
            out.put(op,shift+(width-op.w)/2,0);
            if(lower.w) out.put(lower,(width-lower.w)/2,op.d+lower.u+2);
            if(n==4) out.put(a[3],2*shift+(width-a[3].w)/2,-op.u-a[3].d-2);
            out.w+=std::max(3,s/6);
            if(integral) {
                out.add(a[0]);out.label("d",s,color,Italic,5);out.add(a[1],1);
            } else bracket(a[0]);
            out.w+=2;
        } else if(derivative) {
            Layout top,bottom;
            Str sign=k=="partial"?"∂":"d";
            top.label(sign,small,color,Italic);bottom.label(sign,small,color,Italic);
            bottom.add(a[1]);
            if(n==3) {
                auto order=a[2];order.carets.clear();
                top.put(a[2],top.w+1,-top.u/2-a[2].d);
                bottom.put(order,bottom.w+1,-bottom.u/2-order.d);
            }
            int width=std::max(top.w,bottom.w)+4;
            out.put(top,(width-top.w)/2,-top.d-2);
            out.put(bottom,(width-bottom.w)/2,bottom.u+2);
            out.line(0,0,width,0,color);out.w=width+4;bracket(a[0]);
        } else if(piecewise || system) {
            Layout first,second;
            first.add(a[0]); first.label(piecewise?" , ":"  ",small,ink::dim);
            first.add(a[piecewise?1:2]);
            second.add(a[piecewise?2:1]);
            if(system){second.label("  ",small,ink::dim);second.add(a[3]);}
            else second.label("  其他",small,ink::dim,Regular);
            out.put(first,11,-first.d-2);out.put(second,11,second.u+2);
            out.line(8,-out.u,4,-out.u+3,color);out.line(4,-out.u+3,4,-3,color);
            out.line(4,-3,1,0,color);out.line(1,0,4,3,color);out.line(4,3,4,out.d-3,color);out.line(4,out.d-3,8,out.d,color);
        } else if(k=="abs" && n==1) {
            out.line(2,-a[0].u,2,a[0].d,color,2);out.add(a[0],6);out.line(out.w+4,-out.u,out.w+4,out.d,color,2);out.w+=8;
        } else if(k=="factorial" && n==1) {
            if(a[0].w>2*s) bracket(a[0]);else out.add(a[0]);
            out.label("!",s,color);
        } else {
            if(k!="group") out.label(k,std::max(10,s*9/10),color,Math);
            if(log) out.put(a[1],out.w,s/3);
            Layout args;
            for(int i=0;i<(log?1:n);++i) {
                if(i) args.label(", ",s,ink::dim);
                args.add(a[i]);
            }
            bracket(args);
        }
        return out;
    }
};
void paint(Surface& g,const MathBox& layout,Rect r,int x,int cy,const Editor* editor=nullptr,const Vec<Caret>* carets=nullptr) {
    g.clip(r);
    for(auto& m:layout.marks) {
        auto b=m.box;b.x+=x;b.y+=cy;
        if(m.type==Paint::Line) g.line(b.x,b.y,b.w+x,b.h+cy,m.ink,m.radius);
        if(m.type==Paint::Box) g.box(b,m.ink,m.radius);
        if(m.type==Paint::Text && b.right()>=r.x && b.x<r.right()) g.text(b.x,b.y,m.text,b.h,m.ink,m.font);
    }
    if(editor && carets) for(auto& c:*carets) {
        Rect b=c.box;b.x+=x;b.y+=cy;
        if(c.cursor==*editor && !editor->selection()) g.box(b,ink::accent,1);
        if(b.x>=r.x-2 && b.x<=r.right()+2 && b.bottom()>=r.y && b.y<=r.bottom())
            g.carets.push_back({b,c.cursor});
    }
    g.unclip();
    if(editor && x<r.x) g.text(r.x,r.cy(),"‹",12,ink::accent,Bold);
    if(editor && x+layout.w>r.right()) g.text(r.right()-7,r.cy(),"›",12,ink::accent,Bold);
}
}
MathBox composeMath(const Row& row,int size,Color color) {
    return Composer{color,nullptr,{}}.row(row,size);
}
int editorHeight(const Editor& e,int size) {
    // Flat text is by far the most common case. Skip building a layout for it.
    if(e.empty() || e.linear || std::none_of(e.row.begin(),e.row.end(),[](auto& p){return !p.slots.empty();}))
        return (size*6+4)/5;
    return composeMath(e.row,size,ink::text).height();
}
void Surface::formula(Rect r,const Editor& e,int size,const Str& hint) {
    editBox=r;hit(r,"caret","公式输入");
    if(e.empty()) {
        if(!hint.empty()) text(r.x+9,r.cy(),hint,std::min(size,12),ink::soft,Regular,r.w-15);
        box({r.x+4,r.cy()-size/2,2,size},ink::accent,1);
        carets.push_back({{r.x+4,r.cy()-size/2,2,size},{}});
        return;
    }
    auto layout=Composer{ink::text,&e,{}}.row(e.row,size);
    // Keep the requested type size when the editor has to scroll vertically.
    // The active slot, not the entire matrix, must fit on a small display.
    int x=r.x+4,cy=r.cy()+(layout.u-layout.d)/2;
    for(auto& c:layout.carets) if(c.cursor==e) {
        if(x+c.box.x>r.right()-10) x=r.right()-10-c.box.x;
        if(cy+c.box.bottom()>r.bottom()-2) cy=r.bottom()-2-c.box.bottom();
        if(cy+c.box.y<r.y+2) cy=r.y+2-c.box.y;
    }
    paint(*this,layout,r,x,cy,&e,&layout.carets);
    if(layout.height()>r.h) {
        int rail=std::max(5,r.h*r.h/layout.height());
        int shift=clamp(r.y-cy+layout.u,0,layout.height()-r.h);
        box({r.right()-3,r.y+shift*(r.h-rail)/(layout.height()-r.h),2,rail},ink::soft,1);
    }
}
void Surface::drawMath(Rect r,const MathBox& layout,int scroll,bool right) {
    int x=r.x-clamp(scroll,0,std::max(0,layout.w-r.w));
    if(right && layout.w<r.w) x=r.right()-layout.w;
    paint(*this,layout,r,x,r.cy()+(layout.u-layout.d)/2);
}
int Surface::expression(Rect r,const Row& row,int size,Color color,int scroll,bool right) {
    auto layout=composeMath(row,size,color);
    if(layout.height()>r.h && size>12)
        layout=composeMath(row,std::max(11,size*r.h/layout.height()),color);
    drawMath(r,layout,scroll,right);
    if(scroll>0 && layout.w>r.w) text(r.x,r.cy(),"‹",12,ink::accent,Bold);
    if(layout.w>r.w+scroll) text(r.right()-7,r.cy(),"›",12,ink::accent,Bold);
    return layout.w;
}
} // namespace arc
