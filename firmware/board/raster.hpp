#pragma once
#include "display.hpp"

namespace arc {
constexpr int LcdW=320,LcdH=240;
constexpr int LcdPixels=LcdW*LcdH;
struct Raster {
    uint16_t* pixels;
    Rect clip{0,0,LcdW,LcdH};
    void draw(const Surface& g);
    void pixel(int x,int y,uint16_t value);
    void roundRect(Rect r,int radius,uint16_t value);
    void line(int x,int y,int x2,int y2,int width,uint16_t value);
    void text(const Brush& cmd,uint16_t value);
};
void presentChanges(const uint16_t* oldPixels,const uint16_t* next,
                    void (*send)(Rect,const uint16_t*));
} // namespace arc
