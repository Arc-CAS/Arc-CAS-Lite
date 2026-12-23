# 弧光 CAS Lite 插件树

v0.0.7 · 固件插件协议 1 · 浏览器插件协议 1 · 会话格式 `ArcLite/1/`

## 运行时装配

缩进表示职责，括号表示需要先注册的插件。所有入口都由工程静态声明。设备不扫描脚本，网页不从第三方站点加载模块。

```text
App
├─ platform                               Driver 的求值与取消端口
│  ├─ 设备 firmware/platform/giac.cpp     独立 Giac context，KhiCAS ARM 运算库
│  └─ 网页 firmware/platform/wasm.cpp     arc.giac 导入，调用网页本机 Giac
├─ syntax                                 受限词法、语法树、输入容量
├─ giac (syntax platform)                 可信命令翻译，计算并提交结果
│  ├─ 变量、函数、假设、精确值、近似值、Ans 和 M
│  ├─ 代数、方程、常微分方程、变换、微积分
│  ├─ 矩阵、向量、初等函数、统计和组合
│  ├─ 物理常数 phys，5 组 46 项
│  └─ Registry::addOperation              可增补的受限 Giac 翻译项
├─ notation (syntax)                      自然书写、单行、转换、排版和光标
│  ├─ presentation.cpp                    只读结果、局部参数名、单行摘要与科学常数符号
│  └─ math_layout.cpp                     乘法间距、上下标、运算符、光标与二维排版
├─ catalog (giac notation)                目录、引导、模板、帮助、变量、屏内键盘
├─ scientific-constants (catalog)         双栏分类、编号、符号、单位与焦点
├─ cas (catalog)                          CAS 工作区、快捷任务与可见历史缓存
├─ history (cas)                          计算历史和详情
├─ graph (history)                        多曲线、视窗、图例、追踪和分析
├─ settings (cas)                         右对齐的设置值、主列表及子页分发
│  ├─ choices                             输入、操作、角度、数域、结果、精度、面板与键盘选项
│  └─ capacity                            两项容量草稿、步进、直接键入和缩减确认
├─ storage (history settings)             显式长度的会话保存和恢复
├─ stat-table (graph)                     可选统计页
│  ├─ Grid / Sheet                        公式、引用、频数、排序与撤销
│  ├─ Metrics / Report                    单双变量与七类回归
│  └─ report、metric、chart               详情、箱线、散点和拟合图
└─ seed-panel (platform notation)         仅设备，矩阵按键、RGB565 与 SPI 输出

独立前端 frontends/web
├─ screen                                 Canvas 绘制、触摸、IME 和屏幕尺寸
├─ keypad                                 新拟物面板、SHIFT、ALPHA、物理键和剪贴板
├─ app-layout (keypad screen)             大屏的四页键盘、折叠与横屏导航
├─ 宿主 main.js                           注册、布局、消息队列、取消、小窗、存储
├─ Worker                                 装配两份本机 Wasm，顺序处理命令
│  ├─ createFirmware                      固件 ABI 和 WASI 最小接入
│  └─ giacRuntime                         编译、实例化、内存预算与上下文回收
└─ Service Worker                         版本化资源、同源离线缓存
```

`Driver`、注册表、主循环和消息队列为最小运行基础。树中 Giac、统计等插件的子项列的是内部服务，不再分配独立的动态对象。主程序的启动和存储管理与运算解释器隔离。

## 固件接口

`firmware/core/app.hpp` 声明 `Plugin`、`Services`、`Registry` 和 `Route`。`plugins.cpp` 的 `registerBuiltins` 先存入 Driver，再按声明顺序调用 `Registry::use`。`App::init` 在任何按键发出前完成启动。额外的静态插件在初始化之后、首次绘制前用 `App::install` 安装。

| 字段或函数 | 契约 |
| --- | --- |
| `Plugin{id,api,needs,install,key,view}` | id 为非空、全局唯一的静态字符串。api 必须等于 1。needs 为空或由空格分隔的已装配 id。install 返回成功标志，key/view 为可空函数指针 |
| `Registry::use` | 检查名称、依赖、协议和 48 个插件上限。在注册表副本执行 install，成功后整体提交。安装回调只应写入传入的注册表，不操作全局硬件 |
| `Registry::add` | 新增 `Route{id,name,hint,paint,handle}`。最多 36 个入口。名称和说明出现在主页，设置固定排到最后，不允许重复或空回调 |
| `Registry::find / hasPlugin` | 按 ID 查页面指针或插件布尔状态。不要跨装配变更保存返回的容器地址 |
| `App::install` | 安装成功后同步 Engine 的 Driver、语法服务与扩展运算表。插件 ID 与依赖字符串在 App 生命周期内必须保持可用 |
| `Registry::addOperation` | 新增一个函数名、参数范围和翻译回调。只允许 1–32 个参数，最多 32 条扩展，拒绝保留标识和重复名称。翻译器的输入是已验证的 Giac 子表达式 |
| `Route::paint / handle` | paint 写屏幕命令、热区和软键。handle 返回 true 结束分发，返回 false 时继续公共命令及编辑器 |
| `Plugin::view / key` | 处理子页面。后安装者优先，遇到第一个返回 true 的回调停止。同一套事件适用于按键和触摸 |

`notation` 的两个显示模块随原插件编译。绘制历史、图形或统计详情时把结果交给 `resultRow`，列表中的只读短文本使用 `mathSummary`。`displayValue` 只为当前结果分配参数标签。复制、带回和会话保存始终读取对应原值。新增列表沿用 `App::renderItems` 的粗体标题和次级说明，不需要每个插件单独处理选中行字重。注册顺序、依赖和接口版本保持不变。

### 可替换服务

| 服务 | 输入与输出 |
| --- | --- |
| `driver.evaluate` | 接收固件构造的单元素向量字符串，返回完整的 Giac 向量文本或明确失败。只能由计算插件调用，用户输入必须先解析 |
| `driver.cancelled` | 在每次请求前后查询平台中断标记，设备还通过 Giac 中断钩子检查。返回 true 不提交当前计算 |
| `parse` | `(Syntax&, const Str&) → bool`，填写 root、nodes 或 error |
| `calculate` | `(Engine&, const Str&, bool commit) → Result`。commit 为 false 时禁止赋值和设置假设 |
| `serialize / edit / formula` | `Row → Str`、`(App&, Editor&, key) → bool`、`(Surface&, Rect, Editor, size, hint)`。自然书写必须与序列化和热区同步 |
| `plot / analyze` | `(Graph&, Engine&, Strings, intervals) → bool`、`(Graph&, Engine&, Analysis, first, second) → bool` |
| `statistics` | `(Sheet&, Engine&, task) → bool`，成功写 report，失败写 error |
| `save / restore` | `App → Str`、`(App&, Str) → bool`。只传可验证的字段，状态无效时不覆盖当前 App |
| `present / readKey` | 设备刷新完整 Surface 和轮询单个命令。Driver 为空闲时不占用绘图循环 |

### 扩展一个函数

下面的示例增加 `average([1,2,3])` 别名，数学结果始终由 Giac 的 `mean` 给出。测试版在 `tests/arm.cpp` 验证该扩展，发行版没有默认安装该别名。

```cpp
#include "app.hpp"

static const arc::Plugin meanAlias{
    "average-alias", 1, "giac",
    [](arc::Registry& r) {
        return r.addOperation({"average", 1, 1, [](const arc::Strings& args) {
            return "mean(" + args.at(0) + ")";
        }});
    }
};

// 在 App::init 之后调用
bool installAverage(arc::App& app) {
    return app.install(meanAlias);
}
```

新增入口时向 `firmware/data/tasks.inc` 追加所属分类、命令名、中文任务、说明、空格分隔的参数名和竖线分隔的示例。只存输入，不存答案。带作用域、命令重排或可选槽的运算需要在 `translate.cpp` 和 `notation.cpp` 增加相应规则。单元测试验证数学结果、绑定和错误路径，ARM 测试同时验证该运算在嵌入式词法表中可用。不得把原始输入拼入任意命令，不能从网络注册回调。

### 扩展一个页面

1. 在 `firmware/core` 定义页面工厂所需的静态绘制和按键回调。绘制从 `a.top` 到 `a.bottom`，使用 `a.drawHeader`、`a.g`、`a.keys` 及 `a.g.hit`。按键回调只在所属页面消费命令。
2. 在安装回调中执行 `r.add({"units","单位","说明",drawUnits,handleUnits})`。需要对话层时使用 `a.open`，在插件 key/view 回调中先核对 `a.page()`，不属于本插件时返回 false。扩充主菜单图标可在 `Surface::icon` 增加线段。
3. 注册后检查编号、F 键、方向键、触摸、返回和停用状态。页面 ID 独立于位置。添加持久化字段时提升会话版本，明确旧数据迁移方法。字符子集由 `tools/font.py` 自动扫描。
4. 将 `App::init` 的第三项传 false 可禁用独立统计页。浏览器调试用 `?statistics=off`。此时主菜单「设置」是 3，CAS 里的 mean、median 和 std 仍可用。这个开关控制注册，当前构建内仍含统计源码。

## 浏览器接口

`main.js` 内的 `Registry.use` 检查 API、名称和前序依赖，调用 `setup(registry)`。`add(group,key,value)` 拒绝相同服务键。`mount` 按注册顺序调用 `mount/*`。`screen` 提供 `mount/screen`，`keypad` 提供 `mount/panel`，`app-layout` 提供 `layout/app` 与 `mount/app-layout`。

设置页分配 `option:<序号>` 和 `set:<序号>` 命令，前者进入选择页，后者提交。`settingChildKey/paintSettingChild` 处理设置插件的子页。常数选择插件通过 `constantsKey/paintConstants` 在 `constantGroups` 和 `constants` 两种焦点间切换，两个状态共用一层页面。插件不应在视图绘制回调中改变数学状态。

新输入设备只需调用 `ui.press(command,{physical,shift})`。触控用 `ui.queue('@tap',kind,x,y)` 或 `ui.queue('@drag',0,dx,dy)`。绘制插件消费固件返回的命令和热区，不根据题目生成标签或结果。传输与生命周期详见[结构手册](STRUCTURE.md)。任何平台都不能从 HTML 反推数学语义或把本地会话上传给运算服务。
