#pragma once
#include "display.hpp"
#include "sheet.hpp"

namespace arc {
struct App;
struct Registry;
struct Route {
    Str id,name,hint;
    void (*paint)(App&);
    bool (*handle)(App&,const Str&);
};
struct Plugin {
    const char* id;
    int api;
    const char* needs;
    bool (*install)(Registry&);
    bool (*key)(App&,const Str&)=nullptr;
    bool (*view)(App&)=nullptr;
};
struct Services {
    Result (*calculate)(Engine&,const Str&,bool)=nullptr;
    bool (*plot)(Graph&,Engine&,const Strings&,int)=nullptr;
    bool (*analyze)(Graph&,Engine&,Analysis,int,int)=nullptr;
    bool (*statistics)(Sheet&,Engine&,int)=nullptr;
    void (*formula)(Surface&,Rect,const Editor&,int,const Str&)=nullptr;
    bool (*edit)(App&,Editor&,const Str&)=nullptr;
    bool (*parse)(Syntax&,const Str&)=nullptr;
    Str (*serialize)(const Row&,bool)=nullptr;
    Str (*save)(const App&)=nullptr;
    bool (*restore)(App&,const Str&)=nullptr;
    void (*present)(const Surface&)=nullptr;
    Str (*readKey)()=nullptr;
    Driver driver;
};
struct Registry : Services {
    Vec<Plugin> plugins;
    Vec<Operation> operations;
    bool addOperation(Operation op);
    Vec<Route> routes;
    Str error;
    bool use(const Plugin& plugin);
    bool add(Route route);
    const Route* find(const Str& id)const;
    bool hasPlugin(const Str& id)const;
};
bool registerBuiltins(Registry& r,Driver driver,bool statistics);
struct History {Str source; Value result;Str note;};
struct Drawing {Strings functions;Window window;bool degree,complex;};
struct Page {
    Str id;
    int choice=0,arg=0,offset=0;
    Str data;
};
struct Item {Str label,hint,command,value{};};
enum class Panel {Auto,Joined,Split,Screen,App};
struct Tape {
    // Inclusive record range. start=-1 pins the most recent calculation.
    int first=0,last=-1,start=-1,panRow=-1,latestLong=-1;
    Rect area{};
    // Only an unselected, bottom-pinned viewport is cached. The cache has
    // a hard primitive budget and never contains a second copy of the session.
    int cachedCount=-1,cachedPreview=-1;
    bool cachedMode=false;
    Vec<Brush> marks;
    Vec<Target> hits;
};
struct SoftKey {Str label,command;bool strong=false;};
using Menu=Vec<Item>;
struct Guide {
    int task=-1,index=0;
    Vec<Editor> fields;
};
struct App {
    Registry plugins;
    Engine cas;
    Surface g;
    Editor input,cell;
    std::array<Editor,4> functions;
    int curveCount=1,curve=0,historyCursor=-1,historyScroll=0;
    Vec<History> history;
    Tape tape;
    Panel panel=Panel::Auto;
    bool expanded=false;
    int preview=-1;
    Vec<Drawing> drawings;
    Graph graph;
    Sheet sheet;
    bool cellEditing=false,tracing=false;
    int traceIndex=0,statTask=0,marker=-1;
    Point tracePoint;
    bool hasTrace=false;
    Guide guide;
    std::array<Editor,4> limits;
    int bound=0;
    int matrixRows=2,matrixCols=2;
    Str route="home",notice,layer,clipboard,hostRequest;
    bool warning=false,shift=false,physical=false,host=false;
    int home=0,settingsIndex=0,settingsOffset=0,top=27,bottom=214,w=320,h=240,body=187;
    Str caption;
    Vec<Page> stack;
    std::array<SoftKey,6> soft;
    Menu items;
    int menuSize()const {return !stack.empty() && stack.back().id=="history"?count(history):count(items);}
    bool init(Driver driver,bool container=false,bool statistics=true);
    bool install(const Plugin& plugin);
    void paint(int width,int height);
    void press(Str key,bool system=false,bool shifted=false);
    void tap(int x,int y,int kind=0);
    void drag(int dx,int dy,int fromX=-1,int fromY=-1);
    void scrollHistory(int steps);
    void panHistory(int row,int pixels);
    void renderBar();
    int inputHeight(const Editor& e,int limit)const;
    int inputSize()const {return 18;}
    int gutter()const {return clamp(w/36,6,16);}
    int insetFor(int maxWidth)const {return std::max(gutter(),(w-maxWidth)/2);}
    void drawHeader(const Str& title);
    void keys(std::initializer_list<SoftKey> entries);
    void fieldBox(Rect rect,const Editor& edit,const Str& hint={},const Str& action={});
    Str page()const {return stack.empty()?route:stack.back().id;}
    Page& screen(){return stack.back();}
    Editor* field();
    Editor* destination();
    void open(const Str& name,int choice=0,int arg=0,const Str& data={});
    void back();
    void go(const Str& name);
    void closeToField();
    void say(const Str& s,bool bad=false){notice=s;warning=bad;}
    void toggleMode();
    void toggleAngle();
    void reset();
    void clip(const Str& content);
    void menu(const Str& title,Menu list);
    void renderItems();
    bool listKey(const Str& key);
    bool execute(const Str& command);
    void calculate(bool approx=false);
    void historyIn(int i,bool answer);
    void startGuide(int id);
    void finishGuide(bool execute);
    void drawGraph(bool record=true);
    bool replot(Window next);
    void trace(int i);
    void startWindow();
    void analyze(Analysis type,int second=-1);
    void editCell(bool preserve);
    bool writeCell(bool right=false);
    bool tableAction(const Str& action);
    void statistics(int task);
    void copyMetric(bool insert);
    void showSettings();
    void openSetting(int index);
    void chooseSetting(int choice);
    void applyCapacity(bool confirmed=false);
    int capacityValues[2]={100,10};
    void remember(const Str& op);
    void trimHistory();
    void softKeyboard(int deck);
};
inline SoftKey soft(const Str& label,const Str& key,bool primary=false){return {label,key,primary};}
inline int dir(const Str& key){return oneOf(key,"up left prev txt:-")?-1:1;}
inline bool arrow(const Str& k){return oneOf(k,"up left down right");}
inline bool textKey(const Str& key){return starts(key,"txt:") || starts(key,"tpl:") || starts(key,"paste:");}
int shortcut(const Str& key);
Str shortcutLabel(int index);
void paintHome(App&);
bool homeKey(App&,const Str&);
void paintCas(App&);
bool casKey(App&,const Str&);
void paintGraph(App&);
bool graphKey(App&,const Str&);
void paintStats(App&);
bool statsKey(App&,const Str&);
void paintSettings(App&);
bool settingsKey(App&,const Str&);
bool paintSettingChild(App&);
bool settingChildKey(App&,const Str&);
bool paintTools(App&);
bool toolsKey(App&,const Str&);
bool editKey(App&,Editor&,const Str&);
bool paintPlot(App&);
bool plotKey(App&,const Str&);
bool paintReport(App&);
bool reportKey(App&,const Str&);
bool paintConstants(App&);
bool constantsKey(App&,const Str&);
bool paintHistory(App&);
bool historyKey(App&,const Str&);
Str saveApp(const App&);
bool loadApp(App&,const Str&);
void drawAxes(Surface&,const Rect&,const Window&,bool grid);
void drawCurve(Surface&,const Rect&,const Window&,const Vec<double>&,Color);
void drawMarker(Surface&,const Rect&,const Window&,double,double,Color,bool);
} // namespace arc
