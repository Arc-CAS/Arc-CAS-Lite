#include "raster.hpp"

namespace arc {
namespace {
struct Glyph {uint16_t code;uint8_t width;uint8_t rows[32];};
constexpr Glyph glyphs[]={
#include "glyphs.inc"
};
const Glyph* lookupGlyph(int code) {
    auto p=std::lower_bound(std::begin(glyphs),std::end(glyphs),code,[](auto& a,int b){return a.code<b;});
    if(p==std::end(glyphs) || p->code!=code) return &glyphs['?'-32];
    return p;
}
Rect intersect(Rect a,Rect b) {
    int x=std::max(a.x,b.x),y=std::max(a.y,b.y);
    return {x,y,std::max(0,std::min(a.right(),b.right())-x),std::max(0,std::min(a.bottom(),b.bottom())-y)};
}
uint16_t blend(uint16_t bg,uint16_t fg,unsigned alpha) {
    if(alpha>=256) return fg;
    unsigned inv=256-alpha;
    unsigned r=((bg>>11)*inv+(fg>>11)*alpha+128)>>8;
    unsigned g=(((bg>>5)&63)*inv+((fg>>5)&63)*alpha+128)>>8;
    unsigned b=((bg&31)*inv+(fg&31)*alpha+128)>>8;
    return uint16_t((r<<11)|(g<<5)|b);
}
uint16_t rgb565(Color c){return uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&0x1f));}
}
void Raster::pixel(int x,int y,uint16_t value) {
    if(clip.contains(x,y)) pixels[y*LcdW+x]=value;
}
void Raster::roundRect(Rect r,int radius,uint16_t value) {
    auto area=intersect(clip,r);
    for(int y=area.y;y<area.bottom();++y) {
        int dy=std::max(0,radius-std::min(y-r.y,r.bottom()-1-y)-1), inset=0;
        while(inset<radius && (radius-inset)*(radius-inset)+dy*dy>radius*radius) ++inset;
        int left=std::max(area.x,r.x+inset),right=std::min(area.right(),r.right()-inset);
        if(right>left) std::fill(pixels+LcdW*y+left,pixels+LcdW*y+right,value);
    }
}
void Raster::line(int x,int y,int x2,int y2,int width,uint16_t value) {
    int dx=std::abs(x2-x),dy=-std::abs(y2-y),sx=x<x2?1:-1,sy=y<y2?1:-1,err=dx+dy;
    if(std::max(x,x2)<clip.x || std::min(x,x2)>=clip.right() ||
       std::max(y,y2)<clip.y || std::min(y,y2)>=clip.bottom()) return;
    for(;;) {
        for(int p=0;p<width;++p) pixel(x+(dx<-dy?p:0),y+(dx>=-dy?p:0),value);
        if(x==x2 && y==y2) return;
        int d=2*err;
        if(d>=dy) {err+=dy;x+=sx;}
        if(d<=dx) {err+=dx;y+=sy;}
    }
}
void Raster::text(const Brush& cmd,uint16_t value) {
    auto b=cmd.box;int x=b.x;
    for(int i=0;i<count(cmd.text);) {
        int from=i,cp=rune(cmd.text,i);
        int advance=textWidth(cmd.text.substr(from,i-from),b.h,cmd.font);
        if(x>=clip.right()) return;
        if(x+advance>=clip.x && cp!=' ') {
            auto* glyph=lookupGlyph(cp);
            int source=glyph->width;
            int height=std::max(12,b.h);
            int width=source==8?std::min(advance,(height+1)/2):std::min(advance,height);
            int left=x+(advance-width)/2;
            // Area coverage preserves 1-pixel strokes when 16-row ideographs
            // are rendered in a smaller status line. All coordinates are integer.
            for(int j=0;j<height;++j) {
                int italic=cmd.font==Italic?(height/2-j)/6:0;
                int y=b.y-height/2+j;
                if(y<clip.y || y>=clip.bottom()) continue;
                int v0=j*16,v1=v0+16;
                for(int k=0;k<width;++k) {
                    int xx=left+k+italic;
                    if(xx<clip.x || xx>=clip.right()) continue;
                    int u0=k*source,u1=u0+source;
                    int area=0;
                    for(int sy=v0/height;sy*height<v1;++sy) {
                        int dy=std::min(v1,(sy+1)*height)-std::max(v0,sy*height);
                        for(int sx=u0/width;sx*width<u1;++sx) {
                            if(!(glyph->rows[2*sy+sx/8]&(128>>(sx%8)))) continue;
                            int dx=std::min(u1,(sx+1)*width)-std::max(u0,sx*width);
                            area+=dx*dy;
                        }
                    }
                    if(!area) continue;
                    auto& dst=pixels[y*LcdW+xx];
                    unsigned alpha=unsigned(area*(cmd.font==Bold?400:338)/(source*16));
                    dst=blend(dst,value,alpha);
                    // The source bitmap has only one weight. Apply a light
                    // horizontal emboldening inside the glyph cell on the LCD.
                    if(cmd.font==Bold && k+1<width && xx+1<clip.right()) {
                        auto& neighbour=pixels[y*LcdW+xx+1];
                        neighbour=blend(neighbour,value,std::min(180u,alpha/2));
                    }
                }
            }
        }
        x+=advance;
    }
}
void Raster::draw(const Surface& g) {
    Rect prior[8];int depth=0;
    clip={0,0,LcdW,LcdH};
    for(auto& c:g.commands) {
        auto b=c.box;auto color=rgb565(c.ink);
        switch(c.type) {
        case Paint::Box:roundRect(b,c.radius,color);break;
        case Paint::Line:line(b.x,b.y,b.w,b.h,c.radius,color);break;
        case Paint::Text:text(c,color);break;
        case Paint::Clip:if(depth<8) {prior[depth++]=clip;clip=intersect(clip,b);}break;
        case Paint::Unclip:if(depth>0) clip=prior[--depth];break;
        }
    }
}
void presentChanges(const uint16_t* oldPixels,const uint16_t* next,void (*send)(Rect,const uint16_t*)) {
    // At most 30 sets of column/page commands per frame. A cursor movement
    // should not retransmit all 153600 bytes over SPI.
    for(int y=0;y<LcdH;y+=8) {
        int x0=LcdW,x1=-1;
        if(oldPixels) for(int j=y;j<y+8;++j) {
            auto a=oldPixels+j*LcdW,b=next+j*LcdW;
            if(std::memcmp(a,b,LcdW*2)==0) continue;
            for(int x=0;x<LcdW;++x) if(a[x]!=b[x]) {x0=std::min(x0,x);break;}
            for(int x=LcdW-1;x>=0;--x) if(a[x]!=b[x]) {x1=std::max(x1,x);break;}
        } else {x0=0;x1=LcdW-1;}
        if(x1>=x0) send({x0,y,x1-x0+1,8},next+y*LcdW+x0);
    }
}
} // namespace arc
