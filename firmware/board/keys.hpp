#pragma once
#include "app.hpp"

namespace arc {
struct Key { const char *normal,*shifted,*letter; };
inline constexpr Key panel[8][7]={
    {{"f1","",""},{"f2","",""},{"f3","",""},{"f4","",""},{"f5","",""},{"f6","",""},{"menu","settings",""}},
    {{"shift","",""},{"optn","catalog",""},{"vars","templates",""},{"up","",""},{"alpha","",""},{"edit","undo",""},{"exit","undo",""}},
    {{"tpl:square","tpl:sqrt",""},{"tpl:power","tpl:root",""},{"left","",""},{"exec","approx",""},{"right","",""},{"toggle","approx",""},{"down","",""}},
    {{"txt:x","angle","a"},{"tpl:log10","power10","b"},{"tpl:ln","tpl:exp","c"},{"tpl:sin","tpl:asin","d"},{"tpl:cos","tpl:acos","e"},{"tpl:tan","tpl:atan","f"},{"tpl:frac","tpl:mixed","g"}},
    {{"txt:(","tpl:abs","i"},{"txt:)","tpl:inverse","j"},{"txt:,","txt:!","k"},{"txt:=","txt::=","l"},{"txt:;","txt:_","h"},{"delete","edit",""},{"clear","reset",""}},
    {{"txt:7","tpl:integrate","m"},{"txt:8","tpl:diff","n"},{"txt:9","tpl:limit","o"},{"txt:*","txt:[","s"},{"txt:/","txt:]","t"},{"next","prev",""},{"templates","compact",""}},
    {{"txt:4","memory:add","p"},{"txt:5","memory:subtract","q"},{"txt:6","tpl:M","r"},{"txt:+","txt:<","x"},{"txt:-","txt:>","y"},{"txt:'","txt: ",""},{"tpl:Ans","memory:clear",""}},
    {{"txt:1","tpl:sum","u"},{"txt:2","tpl:prod","v"},{"txt:3","matrix","w"},{"txt:0","tpl:pi","z"},{"txt:.","txt:e",""},{"tpl:exp10","tpl:inf",""},{"exec","approx",""}}
};
inline Str keyCommand(const App& device,int id) {
    if(id<0 || id>=56) return {};
    auto& k=panel[id/7][id%7];
    if(device.layer=="shift" && *k.shifted) return k.shifted;
    bool digitKey=std::strncmp(k.normal,"txt:",4)==0 && digit(k.normal[4]);
    if((starts(device.layer,"alpha") || (device.page()=="constants" && !digitKey)) && *k.letter)
        return Str("txt:")+k.letter;
    return k.normal;
}
} // namespace arc
