# 弧光 CAS Lite 文件、接口和 UI 映射

v0.0.7 · C++17 设备端 · WebAssembly 配套 APP · 插件 API 1

## 目录

以下为交付源码和构建产物的用途。`firmware` 可以脱离 `frontends` 构建和运行。文件名区分大小写。

```text
.
├── .codex/agents/arc_guard.toml          只读开发约束 agent 定义
├── .gitattributes / .gitignore           文本换行、二进制与构建目录规则
├── AGENTS.md                             本仓库工作入口及只读边界
├── LICENSE                               GPLv3
├── README.md                             用户帮助、能力、限制和部署
├── package.json / start.bat / start.sh   Node 脚本和本地启动入口
├── firmware/
│   ├── core/
│   │   ├── base.hpp                      公共容量、值、语法、驱动与计算会话
│   │   ├── syntax.cpp                    词法、优先级、矩阵与十进制文本
│   │   ├── translate.cpp                 绑定作用域、命令映射和输入验证
│   │   ├── engine.cpp                    Giac 请求、定义域、结果与事务
│   │   ├── editor.hpp / editor.cpp       模板表、编辑、导航、快照
│   │   ├── notation.cpp                  算式与自然书写双向转换
│   │   ├── display.hpp / display.cpp     显示列表、配色、热区和图标
│   │   ├── presentation.cpp              显示编号、Giac 输出约定与单行预览
│   │   ├── math_layout.cpp               二维排版、基线、光标与裁剪
│   │   ├── app.hpp / app.cpp             插件服务、路由、栈、公共控件与输入
│   │   ├── plugins.cpp                   协议、依赖、注册与内置插件
│   │   ├── workspace.cpp                 主页、CAS、记忆、历史和详情
│   │   ├── catalog.cpp                   分组、引导、变量、模板、帮助与屏内键盘
│   │   ├── constants_ui.cpp              双栏科学常数、子脚本与分类导航
│   │   ├── settings.cpp                  设置主列表、choices 与 capacity 子页
│   │   ├── graph.hpp / graph.cpp         实函数采样、视窗与分析
│   │   ├── plot_ui.cpp                   曲线输入、画布、菜单与坐标表
│   │   ├── sheet.hpp / sheet.cpp         表格引用、批量编辑、排序与重算
│   │   ├── statistics.cpp                统计报告、回归、频数与拟合采样
│   │   ├── table_ui.cpp                  表格页、报告、详情与统计图
│   │   └── storage.cpp                   会话编解码、容量与恢复
│   ├── data/
│   │   ├── tasks.inc                     7 组 81 个运算任务和可改写输入
│   │   └── constants.inc                 5 组 46 个科学常数、定义与单位
│   ├── platform/
│   │   ├── giac.cpp                      原生 Giac 上下文和计算器 OS 边界
│   │   └── wasm.cpp                      Wasm C 接口与 UI 消息编码
│   ├── board/
│   │   ├── h750.hpp                      引脚、寄存器及 QSPI 传输
│   │   ├── boot.cpp / boot.ld            片内启动、时钟、FMC、缓存和装载
│   │   ├── loader.cpp / loader.ld        目标 SRAM 中的外部 Flash 编程驱动
│   │   ├── startup.cpp                   应用向量、C++ 构造、堆与系统调用
│   │   ├── layout.ld / seed.ld           公共段定义与目标存储布局
│   │   ├── seed.cpp                      SysTick、按键、SPI、主循环
│   │   ├── keys.hpp                      8×7 实体矩阵及副键翻译
│   │   └── raster.hpp / raster.cpp       RGB565 软件光栅器与脏区发送
│   ├── vendor/
│   │   ├── khib-source.tgz               官方 KhiCAS 源码构建子集与包内 ARM 运算档案
│   │   └── unifont-16.0.04.hex.gz        1 位点阵上游输入
│   └── licenses/                         NOTICE、OFL、GCC-RUNTIME、NEWLIB 的 txt 文本
├── frontends/web/
│   ├── index.html / app.webmanifest      页面骨架和安装元数据
│   ├── arc.svg / arc-192.png / arc-512.png
│   ├── device.css / shell.css            新拟物面板与容器适配
│   ├── app-layout.css / app-layout.js    大屏键盘与自动行列
│   ├── ui.js / templates.js              DOM、矢量图标和外壳模板预览
│   ├── keypad.js                         面板、物理键盘及剪贴板输入
│   ├── main.js                           注册表、布局、消息队列、停止、存储和小窗
│   ├── screen.js                         Canvas 命令、屏幕按钮层、指针与 IME
│   ├── bridge.js                         Wasm 内存调用与 Giac 实例生命周期
│   ├── worker.js                         本机计算线程
│   ├── sw.js                             同源静态资源缓存
│   ├── firmware.wasm                     C++ 固件核心的网页编译产物
│   ├── giac/giac.js / giac.wasm          上游加载器与本机计算引擎
│   └── licenses/                         NOTICE、Giac-GPL-3、LGPL-2.1、LGPL-3、
│                                          emscripten、libcxx、musl、cloudlibc、
│                                          wasi-LICENSE、wasi-LICENSE-APACHE、
│                                          wasi-LICENSE-APACHE-LLVM、wasi-LICENSE-MIT
├── tests/
│   ├── arm.cpp / mps2.ld                 Cortex-M7 测试程序及仿真映射
│   ├── arm_check.py / images.py          仿真断言、镜像与加载器验证
│   ├── host.mjs / cases.mjs              加载真实引擎和固件、任务期望
│   ├── codata.json                       独立于固件定义表的 NIST 数值与单位
│   ├── engine.test.mjs                   运算、恒等式、精度、过界与变量
│   ├── editor.test.mjs                   导航、模板、状态、引导与插件
│   ├── presentation.test.mjs             结构模板、目录结果、字形与参数身份
│   ├── layout.test.mjs                   版面、点击区域、翻阅、设置提交和回退
│   ├── graph.test.mjs / sheet.test.mjs   图形及统计回归
│   └── browser.mjs                       桌面、触摸、小屏、停止、断网和单文件
├── tools/
│   ├── 对照员.md / guard.mjs             只读约束角色及文件清单
│   ├── assets.py / vendor.py             校验、受限解包、移植配置和源码裁剪
│   ├── arm.py / font.py                  交叉编译、链接、镜像头与点阵子集
│   ├── capture.py / icons.py             仿真帧转 PNG、应用图标
│   ├── web.py / portable.py              Wasm 编译、离线静态包和单文件组装
│   ├── serve.mjs                         本地静态站点
│   └── release.py                        交付检查、设备包和 SHA-256 清单
├── docs/
│   ├── DEVELOP.md / STRUCTURE.md          开发记录与本手册
│   ├── PLUGINS.md / HARDWARE.md           插件树、接线、分区与烧录
│   └── images/                           firmware、home、natural、templates、phone、
│                                          intersection、marked、statistics、regression、chart、
│                                          history-320、mixed-320、horizontal-320、constants-320、
│                                          constants-end、phone-history、phone-folded、formula-*、
│                                          catalog-320、variables-320、settings-320、settings-input、
│                                          settings-digits、settings-capacity
├── .cache/                               本地构建工具和可选下载，Git 忽略
├── build/                                解包、对象、ELF、map、测试帧与日志，Git 忽略
└── dist/                                 设备镜像、源码和网页 ZIP、独立 HTML 与校验清单
```

## 两条运行链路

设备从片内 `Boot` 启动，验证专用应用头并从外部 Flash 复制到可执行 SDRAM。`Reset_Handler` 设置 FPU、运行时、全局对象和中断，进入 `firmwareMain`。`scanKey → keyCommand → App::press → App::paint → Raster::draw → presentChanges` 形成主循环。仅屏幕局部改变时按带刷新。数学请求经过 `Engine::ask → evaluateGiac → giac::gen::eval`，用 `gen::print` 序列化。设备不加载浏览器文件。

配套 APP 从 `index.html → main.js → worker.js` 启动。Worker 先初始化 `firmware.wasm`，后加载同源 `giac/giac.wasm`，收到 ready 后处理队列。`screen.js` 只消费绘图命令，数值、符号与交互都是 C++ 产生的。一个操作只处理一次，超时时主页面终止该 Worker，创建新实例并恢复最近一次提交的快照。所有计算留在浏览器，静态服务没有动态计算 API。

## 计算内核

### 基础类型

- `Str` 为 UTF-8 的 `std::string`，`Vec<T>` 为 `std::vector<T>`，`Strings` 是字符串序列。`count` 给出带符号长度，`wrap/clamp` 供导航与 UI 限界，`digit/alpha/word/space/identifier` 处理词法。`number/decimal/natural/real` 分别用于整数输出、坐标显示、限定整数字段和有限实数读取。显示所用 double 不回写精确对象。
- `starts/has/oneOf/trim/replaceAll/join/split/list/unlist` 用于名称匹配、参数组装和向量拆分，嵌套分隔须开启 split 的第三项。`rune` 读取 UTF-8 码点。`normalized` 统一 π、乘除、全角符号、导数撇号、上下标和根号。`constant` 按大小写敏感 ID 查表。
- `Value{raw,exact,approx,numeric,echo}` 依次表示可复用的引擎表达式、展示文本、小数、数值来源和原式回显标志。`show` 选择当前展示值，`about` 选择 ≈。`Result{value,error,note}` 对 error 为空的调用返回真。`Session` 保存 ans、memory、bindings、assumptions。`find` 精确查变量或函数名，`Binding.definition` 在可验证时保留代入前的函数体与定义时捕获值，避免 `x/x` 在 0 处被简单视为 1。
- `Options` 默认弧度、实数、自然书写、引导、精确、网格开、系统键盘开，显示 12 位、数值求解 24 位。`Driver` 提供 evaluate/cancelled。`Operation` 将受信任的静态扩展翻译器与允许参数个数绑定。

### 输入和作用域

1. `Syntax::parse` 委托 `Parser::lex` 完整分词。`here/take/atom` 读取词元，`primary/sequence/expression` 处理括号、函数、向量矩阵和运算符，`put` 写入节点池。`fail` 记录第一个错误。`Expr` 节点为 Number、Name、Binary、Unary、Call、Vector，子项存节点下标。赋值、比较、加减、乘除、前缀正负、幂和后缀按优先级解析。幂右结合。矩阵可用空格或逗号分列、分号分行。
2. `numberLiteral` 以十进制数字和指数生成整数比文本，约分交给 Giac。`taskCall` 组合任务，二元系统整理为两组向量。`Engine::compile` 通过可替换 parse 服务建立树，`Compiler::emit/node` 遍历。`lookup/functionName` 查询规则和别名。`call` 检查个数及绑定位置，`requireNatural/checkShape` 验证离散参数和 Giac 返回的矩阵维数。`derivative` 翻译自定义函数、导数撇号和微分方程的未知函数。
3. `bind` 使求导、积分、极限、求和、代入、求解中指定的名称在局部可用。边界或代入值回到外层作用域。`name/value` 读取局部、变量、常量、表格引用、Ans 和 M。普通符号加 `arcv` 前缀避免与引擎命令重名，`visible` 还原显示，`renamed` 对整词换名。自定义函数通过 Giac 参数代入或匿名函数求值。图形及定积分使用独立 `arcaxis`。`DEG` 在语法翻译时转换圆三角及反三角参数。双曲函数和 arg 不换算。
4. `Engine::run(source,commit)` 处理顶层赋值、假设、清除，成功后提交到变量表和 Ans。无效输入或无法格式化的结果不替换上个有效答案。`assume/clear/reset` 使固件表与 Giac 环境同步。`remember` 对已有 M 和输入发出 normal 请求。`reusable` 只允许受限的既有结果重入计算。`reuseNumber` 将长小数按原有位数交给 Giac 的整数比与 evalf 进行带回，避免降至机器精度。`Engine::stopped` 统一查询中断。`ask` 对固件生成的指令包一层方括号以区分等式与赋值、精确值与小数，检查错误标记，清除 list/matrix 前缀。`pair` 通过 evalf 生成可选近似值，`shortNumbers` 去掉无意义的终止零。`integral` 由 Giac 求解候选奇点、排序、计算各段反常积分和求和。不能确认收敛时报告错误。
5. `solve` 识别常见分母、负幂、平方根和对数约束。恒等式需要结合原定义域。周期三角方程临时打开 Giac 的全周期解选项。`midExpression` 利用 Giac 的 sort、size、iquo、切片和 mean 选择中间项。所有数学结果都来自 Giac。

| 输入组 | 支持的名称 |
| --- | --- |
| 常量和会话 | `pi e i inf infinity Ans ans M phys clear assume :=` |
| 初等与数值 | `sin cos tan cot sec csc asin acos atan atan2 acot sinh cosh tanh asinh acosh atanh exp sqrt root nthroot cbrt abs Abs ln log log10 sign ceil floor re im arg conjugate conj erf erfc sinc approx N vpa evalf min max frac piecewise` |
| 数论和统计 | `factorial gcd lcm mod rem binomial nCr nPr mean median variance std stddev` |
| 代数 | `simplify factor expand cancel together normal trigsimp expand_trig radsimp apart partfrac collect subs subst` |
| 方程 | `solve solveset nsolve fsolve dsolve ode desolve`。二元方程组模板输入两式两变量。`pde/pdsolve` 显式返回不支持 |
| 微积分 | `diff derivative partial integrate int integral limit lim leftlimit rightlimit sum symsum prod product series taylor laplace ilaplace grad gradient jacobian hessian` |
| 线性代数 | `matrix Matrix det inv transpose rank trace norm rref eig eigenvals eye dot cross` |

常数表按 `1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ` 编号。`h hbar c eps0 mu0 Z0 G lP tP` 属于普适常数。`muN muB e phi0 G0 KJ RK` 属于电磁常数。`mp mn me mmu a0 alpha re lambdaC gammaP lambdaCp lambdaCn Rinf mup mue mun mumu mtau` 属于原子与原子核。`mu F NA k Vm R c1 c2 sigma` 属于物理与化学。`gn atm RK90 KJ90` 属于采用值。单位、全名和定义在 `constants.inc`，理想气体摩尔体积的基准为 273.15 K、101325 Pa。

## 编辑器与显示

`Row` 是由 `Part` 组成的序列。文字、原子或模板名称存入 text。模板拥有 slots，矩阵的 cols 表示列数，按行存单元格。`Cursor.path` 每两项为父序列中的节点下标和槽下标，pos 表示当前层字符之间的位置。`Draft.anchor` 为同层选区起点，负数表示无选区。`EditState` 使用紧凑标记保存节点、光标、选择与输入模式。

| 文件 | 入口与责任 |
| --- | --- |
| `notation.cpp` | `templateById` 查模板。`plain/append` 处理文字，`Reader::convert/precedence` 将语法树转换成行，`readMath` 在不适合排版时保留原始文字。`simple/grouped/atomic/wrapArg/piece/writeMath` 输出括号、幂、分数、矩阵与函数代码 |
| `editor.cpp` | `current/parent/valid/locate` 定位，`selected/selection/empty/select/dropSelection/splice` 管理选区与插入。`source/submit/label` 区分草稿、正式表达式与槽名。`optional/findMissing` 找必填空槽。`load/clear/paste/type/block/insert/insertTask/operandStart` 处理输入。无显式选区时先找到末尾操作数，完整保留标识符的数字和下划线，分离前置系数及带符号的十进制指数。`direction/move/erase` 实现光标、逐级退格和解包。`resize/matrix` 调整矩阵。`encode/decode/snapshot/restore/push/save/undo` 管理撤销与草稿。`switchMode` 转换自然与单行 |
| `display.cpp` | `Rect::right/bottom/cx/cy/contains/inset` 为几何操作。`advance/textWidth/fitText` 估计字宽。`Surface::begin/box/line/text/center/endText/clip/unclip/dot/icon` 写绘图命令。`hit/button/target/nearest` 处理热区与光标命中 |
| `presentation.cpp` | `constantBase` 给出科学常数主符号的 UTF-8 结束偏移。`parameter/identifiers/localized` 识别并分配局部名称。`displayValue(Value,bool)` 给出所选精度下的显示文本。`resultRow(Value,bool)` 通过 `conditions/resultConventions` 按 Giac 输出格式组织逻辑连接和分段条件。`mathSummary(Str)` 用于无二维排版空间的摘要 |
| `math_layout.cpp` | `Layout` 记录宽度和数学轴上下高度。`put/add/label/line/bars` 合并局部元素。`wordGlyph/single/numericStart/namePart/isSymbol/subscriptEnd` 判断数字、独立符号和下标边界。`compound/productMark` 选择括号和乘法标记。`Composer::row/part` 为槽、分数、指数、根式、积分、求和、矩阵和分段排版。`paint` 平移裁剪，`Surface::formula` 跟随光标并记录触点，`expression` 绘制只读表达式 |

`workspace.cpp` 的 `answerRow` 供历史与详情绘图，`answer` 保留复制和带回所需的原有文本。对引擎产生的整数参数和积分常数，先从原始值中找出带用户前缀的标识，再按首次出现顺序独立分配序号。重新排版无需保留全局计数。切换近似、视窗或历史焦点时不可将显示别名写入 `Value`。单行编辑保留原字符。自然输入中的空隙和合并符号仍保留原光标位置。

模板 ID 顺序为 `frac sqrt power definite diff limit matrix indefinite higher partial sum prod mixed cube cbrt root abs inverse factorial index log piecewise vector system`。分式的槽为分子、分母，幂为底数、指数，任意根为被开方数、根指数，积分为函数、变量、下限、上限，高阶导数为函数、变量、阶数。求和与连乘为通项、变量、下限、上限。矩阵行列上限各 12。编辑矩阵时模板开头追加末行、末列的加减入口。`typed` 区分单行式输入和专用模板，`preset` 标记平方、立方等预填结构。可选参数只在提交时省略，缺少一端积分界限时定位到该空框。

## 应用控制器

- `App::init/install` 装配服务。`go/open/back/closeToField` 管理顶层路由及至多 12 层 Page。`field/destination` 区分当前可编辑区和工具菜单目标。`page/screen` 给出当前页名与栈顶。设置与主页为固定服务入口，功能列表源自注册表。`Registry::use/add/addOperation/find/hasPlugin/registerBuiltins` 及每项 install 回调见[插件树](PLUGINS.md)。
- `press` 按修饰层、全局动作、F 键、列表、子页插件、顶层页面、公共命令、编辑器的顺序分发。`tap/drag` 处理点击、双点、选择、滑动与拖图。`paint` 每帧重建命令、热点、菜单数组和底栏。`drawHeader/fieldBox/keys/menu/menuSize/renderItems/listKey/renderBar` 处理公共控件。`shortcut/shortcutLabel/dir/soft` 用于键名、方向、编号和软键。`say/clip/toggleMode/toggleAngle/reset` 处理提示、当前剪贴板、结果、角度和清空。
- `paintHome/homeKey` 使用插件顺序绘制入口和编号。`paintCas/casKey` 管理草稿、快捷任务与逐条浏览。`calculate/remember/trimHistory/historyIn` 提交计算、改变 M、裁剪容量和带回输入。`answer/line/paintHistory/historyKey` 呈现原式、当前结果与详情。浏览下标 `2*i` 是第 i 条的输入，`2*i+1` 是结果，`-1` 表示正在编辑。
- `paintTools/toolsKey/execute/editKey` 实现共用工具层，`actualTask/indexOf` 解析当前任务和受限命令下标，`startGuide/guideView/finishGuide` 初始化各参数编辑器、示例、步骤和提交。`templateColumns/templateMark/templatesView` 画模板图标，`softKeyboard` 提供屏内数字、函数、字母输入，`message` 做换行和滚动。`showSettings/paintSettings/settingsKey` 展示设置，主列表只导航，不直接修改离散值。

### 公式和历史区的尺寸

`MathBox` 存放排版完成的宽度、上伸量、下伸量及绘制指令。`composeMath` 从 Row 生成显示盒，`editorHeight` 对空行和纯文本作快速测量，`Surface::drawMath` 根据目标和水平偏移绘制。`inputSize/inputHeight/gutter/insetFor` 管理输入字号、内容高度和页边距。空框和根式随字号取整。分式的子项约为当前字号的 92%，指数和导数约 78%，小上下限约 68%，保留 11–12 像素的字号下限。定积分号用线段随正文身高伸展，上下限分别在符号之外居中。输入框超过可用空间时移动可视区域跟随光标。

`App::renderItems` 在列表所有行使用粗体主标题和 `ink::hint` 常规体小字。无副标题时主标题居中对齐行高，有说明且宽度达到 500 像素时改为左右并列。`Raster::text` 仅在粗体字形的裁剪边界内增加横向笔画覆盖。

`Record::height/measure` 分别累加和取得原式、结果及说明的自然高度。`starter/drawTape` 在没有记录时呈现入门任务，有记录时从最新项向前填充，检查余下位置是否够显示一条完整结果。`Tape.first/last/start` 描述当前窗口与顶端锚点，start 为负表示停靠最新记录。`marks/hits` 缓存未选择时的有限显示列表，最多 256 条命令和 40 个按钮。`scrollHistory/panHistory` 负责纵向按记录滚动和单条公式水平偏移。点击 `panPrev:`、`panNext:` 或 `tapeRail` 只改变阅读位置。`resume` 返回输入。上移浏览时隐藏输入光标，EXE 带回原式或与显示精度对应的原始结果文本。空草稿下 EXE 只重用上次原式，不重复赋值。历史详情上下键滚动内容，历史列表根据 menuSize 只取可见范围。

### 常数和设置子页

- `paintConstants/constantsKey` 是 `scientific-constants` 的显示和输入入口。左右焦点用 `constantGroups/constants` 表示，Page.arg 保存分组，choice 为组内下标，offset 为右侧第一行。`divider/firstConstant/available/selectGroup/pick` 计算栏宽和分组范围、切换焦点并插入常数。`twoLines/sign` 负责窄屏折行与下标。两栏约 37∶63，宽屏居中并在名称右边显示单位。按 `category:i` 进入类别，`constant:i` 插入对应符号。按 ← 或 EXIT 从右侧退回左侧，保留选中项。
- `Item.value` 与 label 分开。设置与统计量使用独立右对齐的值列，项目名称使用正文色。`Setting` 与 `Choice` 分离选项的标识、展示名和数学值。`optionsFor/activeOption/selectedIndex` 返回候选、读取有效值、定位当前勾号。`openSetting` 响应 `option:i` 打开 choices，`chooseSetting` 响应 `set:j` 写入已选择的值后关闭。`paintSettingChild/settingChildKey` 负责子页。方向导航只动高亮，F1 或 EXE 提交，F2 或 EXIT 取消。鼠标与数字直接选中。面板布局索引 0–4 对应 auto、joined、split、screen、app，命令 `layout:…` 返回容器执行，不在固件内创建 DOM。
- `capacity` 以 `capacityValues[2]` 暂存计算和绘图上限。`less:i/more:i/capacityField:i` 调整当前行。计算数范围 1–1000，步长 10，绘图数范围 1–100，步长 1。`applyCapacity` 在减少已存记录前进入 confirm。输入、精度、结果、角度、计算数域、低功耗、APP 键盘和布局均用选项列表。
- `Options.lowPower` 降低采样数至 96–220 个间隔，APP canvas 使用一倍像素密度，数学精度不变。`Panel` 表示外壳布局偏好。屏幕逻辑单位对应 CSS 像素，大屏按可用宽高重排内容。框架以大小独立的热区包围可见软键，320×240 下可见键高为 26，命中高度为 32。手机竖屏 APP 分别为 32 与 40。

## 图形与统计

`Window::valid/change/bound` 验证范围、变换视窗并将边界转为 Giac 有理数代码。`axisCode` 将独立 X 和 x 绑定到局部轴。`Graph::draw` 在所有曲线采样成功后更新屏幕，`sample` 使用 Giac 的 linspace、map 和 evalf，`asReal` 只取有限实数。`fit` 只计算视口投影，`at` 用 Giac 的局部函数查询精确坐标并保留原函数在奇点处的空缺，`analyze` 对所选曲线、导数或两式之差调用 solve 和区间 fsolve，代回、去重、按横坐标排序。残差阈值为 10⁻⁷，去重横坐标相对阈值为 10⁻⁹，定积分走 `Engine::integral`。采样不作为 CAS 方程证明。

`paintGraph/graphKey/drawGraph` 操作函数列表和绘图记录。`px/py/sampleX/curveName/coord` 映射坐标与标签。`drawAxes/drawCurve/drawMarker` 绘轴、网格、曲线和标记。像素采样间隔数按宽度限制在 96–540。越过整屏的陡跳按断开处理。`replot/trace/startWindow/analyze` 更新视窗、查询坐标、创建编辑器与提交。`plotView/windowView/coordinates/paintPlot/plotKey` 分发绘制、视窗、坐标、分析、交点与历史页。

`Grid` 保存三列源文本、光标和频数标志。`Sheet::source/address/commit/write/paste/edit/recalc/resolve` 处理存取、提交、粘贴、行列操作和递归求值。`reference/references` 解析和重写单元格引用。`makeRoom/emptyRow/usage` 管理容量与空行。Cell 的 status 为 0 待求值、1 活动、2 已完成，用于检测环。编辑成功后清除派生值，保留原式。排序由 Giac 对值与原行号组成的有序对排序。删除被引用行会留下 `#REF`。统计页输入禁止赋值。

`Sheet::analyze` 的 task 为 0 单变量 X、1 单变量 Y、2 双变量、3–9 七种回归。`observations` 用 Giac 的 map、seq、flatten 按正整数频数生成观测。`Metrics::add/basic` 组织 size、sum、mean、variance、stddev、stddevp、covariance、correlation 请求。四分位数用已排序样本两半的中位数，奇数时排除正中项。线性、多项式回归分别使用 linear_regression 与 polynomial_regression。对数、指数、幂和反比模型先由 Giac 在相应变换空间拟合，再由 Giac 还原系数并计算决定系数。`bounds` 仅用于绘图范围。`Report` 保存有序指标、散点、箱线和拟合采样。

`editCell/writeCell/tableAction/statistics/copyMetric` 管理输入、表格动作、执行和复用。`paintStats/statsKey` 负责表格，`paintReport/reportKey/chart` 负责模型选择、报告、详情和图表。

## 子页面与 F1–F6

| 当前页 | F1 | F2 | F3 | F4 | F5 | F6 |
| --- | --- | --- | --- | --- | --- | --- |
| home | CAS | 图形 | 统计 | 设置 | APP 小窗 | 帮助 |
| cas | 运算 | 模板 | 变量 | 编辑 | 历史 | 计算 |
| 逐行历史 | 带入 | 返回 | 详情 | 切换 | 历史 | — |
| groups、一般列表 | 选择 | 返回 | — | — | — | — |
| tasks、catalog | 填写或插入 | 返回 | 示例 | 模板 | 说明 | — |
| guide | 下一项或计算 | 取消或上一步 | 示例 | 模板 | 变量 | 插入 |
| templates | 选择 | 返回 | — | — | — | 当前模板名称 |
| matrix | 插入 | 取消 | 行列 | — | — | — |
| vars | 选择 | 返回 | — | — | — | 清除所选绑定 |
| keyboard | 完成 | 数字或函数 | 字母 | 模板 | 符号 | 编辑 |
| history | 查看 | 返回 | 重用 | 清空 | 切换 | 删除 |
| detail | 重用 | 返回 | 切换 | 复制 | 绘图 | 删除 |
| graph | 绘制 | 新增 | 删除 | 示例 | 模板 | 变量 |
| plot | 函数 | 放大 | 缩小 | 追踪或退出 | 视窗 | 分析或坐标 |
| window | 应用 | 取消 | 上一项 | 下一项 | — | — |
| analysis | 选择 | 返回 | 范围 | — | — | — |
| analysisResult | 标记或返回 | 返回 | 上个 | 下个 | — | 切换 |
| coordinates | 追踪 | 返回 | 切换 | 上页 | 下页 | — |
| statistics | 统计 | 回归 | 表格 | 修改 | 模板 | 写入 |
| 编辑单元格 | 运算 | 取消 | 变量 | 编辑 | 模板 | 写入 |
| report | 详情 | 返回 | 切换 | 复制 | 带入 | 图表 |
| metric | 带入 | 返回 | 切换 | 复制 | — | — |
| chart | 返回 | 上个 | 下个 | — | — | — |
| settings | 更改 | 返回 | 帮助 | — | — | 系统键盘选择，仅 APP |
| choices | 确定 | 取消 | — | — | — | — |
| capacity | 保存 | 取消 | — | — | — | 步长提示 |
| constantGroups / constants | 选择 | 返回 | — | — | — | SI 提示 |
| confirm | 确认 | 取消 | — | — | — | — |

主菜单默认顺序来自 routes。停用统计后设置为 3。其他列表包括 `memory symbols assumptions edit help drawings viewMenu intersection summaries regress manage`。`message` 用方向键滚动。`MENU` 回主页，`EXIT` 优先退出追踪、标记、当前引导步骤或弹层，EXE 执行。`F7/F8/F9/F10` 对应运算、变量、主页、清输入。按键表完整说明见[硬件指南](HARDWARE.md)。

## 存储与主机 ABI

`storage.cpp` 的 Writer 用 `put/value/draft` 写入 `ArcLite/1/` 和长度前缀字段。长度为 UTF-8 字节数，格式为十进制长度、`/`、内容，无需转义分隔符。Reader 的 `get/read/flag/value/draft` 检查长度、类型、上限和结束位置。`saveApp/loadApp` 的字段顺序为设置、Ans 和 M、变量和函数、假设、CAS 草稿、曲线草稿、计算历史、绘图历史、工作表、单格草稿、低功耗开关。v0.0.7 早期快照可缺少末尾开关，按关恢复。草稿标志字节 1/2/3/4 分别表示结构开始、槽、关闭和多字节原子。读取到临时 App，检查成功后切换。原始内存、指针、撤销栈、剪贴板、当前子页、采样与报告不持久化。快照最多 2 MiB，历史还有 768 KiB 总文本预算。

设备端的 `evaluateGiac` 使用一个 context，设置控制中断、引擎安全模式、数字位数和容量，避免调用原设备交互式 shell。旧系统的文件读写、Logo 显示、脚本和交互输入接口在平台层关闭，数学菜单不会暴露这些指令。`h750.hpp` 的 `reg/replace/barrier/wait/delayCycles` 与 `Pin::base/mode/out/read` 封装裸机 I/O。`enableStorage/transfer/storageID` 供 Boot 和加载器调用。`clockTree/dram/regions/cache/Boot` 初始化芯片并搬移应用。`Init/SectorErase/Write/Read` 与 `ready/writeEnable/valid` 完成编程加载器约束。`Reset_Handler/Default_Handler/_sbrk/arcHeapPeak` 和最小 Newlib 调用负责启动、故障与内存。`setupKeys/scan/scanKey/keyCommand` 消抖解码，`setupScreen/transferScreen/command/setWindow/present` 操作 SPI。`lookupGlyph/intersect/rgb565/blend` 与 `Raster::pixel/roundRect/line/text/draw` 合成点阵和颜色，`presentChanges` 发送变动行带。

网页 ABI 为 wasm32 小端，指针及长度是 32 位。`arc.giac(in,len,out,max)` 同步返回写入字节数或负数。宿主只对由固件生成的表达式求值。`wasi_snapshot_preview1` 仅提供 random_get 及拒绝未用文件描述符的三个接口。

| 导出 | 调用方式 |
| --- | --- |
| `_initialize() / init(withStats)` | 每实例一次。init 返回装配是否成功 |
| `input()` | 返回输入区地址。每次最多写入 65536 个 UTF-8 字节，不要求末尾 NUL |
| `event(bytes,x,y,flags,width,height,panel,fromX,fromY)` | 按缓冲内容派发事件后生成一帧 JSON。空字符串只重绘。普通键 flags 位 0 表示物理，位 1 表示 Shift |
| `evaluate(bytes)` | 集成测试通道，返回 `=精确值\n近似值` 或 `!中文错误`，与 UI 共享会话 |
| `templates()` | 返回 `[[id,label],…]`，可选外壳直接消费 |
| `state() / chunk(bytes,first) / restore()` | 导出快照、按块传入快照和提交。restore 返回成功标志 |
| `reconnect()` | Giac 实例更换后仅重建复数域和假设，避免重放历史 |

指向输出的字符串以 NUL 结尾，调用方必须在下一次调用前复制。`wasmEval/quoted/rect/flag/coordinates/describe` 用于编码。`@tap` 消息用 x、y 表示逻辑位置，flags 为 0 轻点、1 延伸选择、2 选择参数、3 模板预览、4 拖动历史滚动条。`@drag` 服务于平移和滚动，x、y 表示位移，fromX、fromY 指明手势起点以区分具体历史行和左右栏。panel 为外壳布局索引。`txt:`、`tpl:`、`paste:`、`memory:` 是常见命令前缀，面板逻辑键使用小写名称。只有静态模块或固件生成的热区能发出内部操作 ID。

帧包括 page、route、layer、editing、matrix、linear、expert、ime、notice、warning、host、width、height、draft、cursor、selected、clipboard、last、ans、memory、count、degree、approx、lowPower、tracing、points、commands 与 targets。last 为最近答案的显示文本，包含局部编号。ans 和 memory 保留精确值，clipboard 保留可复制的原始文字。绘图命令 `[kind,x,y,a,b,rgb,k,font?,text?]` 中 kind 0 为圆角矩形，1 为线段，2 为文字，3 和 4 为裁剪入栈和出栈。线段的 a、b 是终点，k 为线宽，可选末位 8 表示坐标为八分之一像素。文字 y 为中轴，a 为预留宽度，b 为字号，font 0–3 为普通、粗体、数学和斜体。按钮为 `[x,y,w,h,key,label,state]`，state 位 0 标识当前键盘焦点，位 1 标识已应用的选项。浏览器映射到 aria-current 和 aria-pressed。设备驱动使用相同命令的 C++ 结构，坐标为整数像素。

## HTML 与浏览器事件

| 元素 | 创建位置与行为 |
| --- | --- |
| `#device` | index.html 整机。data-layout 取 joined、split、screen、app。data-layer、data-page、data-ready、data-busy 反映状态 |
| `#display-shell / #bezel / #display` | 屏幕容器、边沿和尺寸边界，ResizeObserver 触发重绘 |
| `#lcd` | 只展示 Canvas。screen.js 的 paint 按顺序执行固件绘图命令，不计算数学结果 |
| `#touch` | 动态无障碍按钮组，data-action 对应固件 key，aria-label 对应 label。指针按下、移动、抬起和滚轮分别用于定位、拖选、模板预览或平移缩放 |
| `#ime / #readout` | 系统输入法桥和读屏实时区。处理 input、compositionend、软键盘删除和换行 |
| `#startup / .ring / #loading / #cancel` | 加载与失败说明、进度环、文字和停止按钮 |
| `#pad-shell / #pad` | 新拟物面板。keypad.js 创建 fn-grid、nav-grid、dpad、science-grid、number-grid。每个数据项声明主命令、SHIFT、ALPHA 与样式 |
| `#app-keyboard / .app-tabs / .app-fold / #app-keys` | 大屏布局按需创建，data-tab 指向 basic、templates、letters、tools。data-command 或 data-template 区分操作和模板 |
| `#resume` | 小窗活动时动态创建，父页面暂停输入，关闭小窗后读取其最后快照 |

`main.js` 用 `Registry.add/use/mount` 组装，`store.read/write` 维护 localStorage 的 `arc-lite.1.session` 和 `arc-lite.1.layout`。`setLayout/smallWindow/press/paste/copy/queue/announce/send/stop/start` 决定外壳、入队、时限、取消与恢复。`worker.js` 在 start/restore/onmessage 中依次发送 starting、ready、busy 或 fatal 和含 id 的帧。`bridge.js` 的 `giacRuntime.make/evaluate/top/capacity/refresh` 保存编译模块，Giac 堆顶达到 24 MiB 后在请求之间重建实例。`createFirmware.memory/string/call` 每次刷新线性内存视图并立即复制输出。

`screen.js` 的 `mount/position/action/tap/focusField/input/draw/measure` 管理设备像素比、逻辑尺寸、选区和 IME。`keypad.js` 的 `key/mount/keyboard` 完成按键转换。`app-layout.js` 的 `templateItems/mark/mount/toggle/switchTab/build/openField/press/key/letterRows/templateKey/refresh/sync` 创建四套外壳键和上下文导航。`ui.js` 提供 el、span、button、svg、icon，`templates.js` 提供 box、stroke、text、fraction、series、templateIcon。`sw.js` 在 install、activate、fetch 中缓存本应用静态资源，缓存名含构建摘要。

## 构建及测试工具

`assets.digest/fetch/extract_giac` 校验 SHA-256，优先使用仓库中锁定的包。`vendor.subset` 重新选取官方源码。`font.font` 从实际源文件生成压缩字形集。`arm.tool/compile_all/library/link` 选择工具、增量编译、归档及链接。`web.compile_wasm/memory_profile/wrap_loader/giac/stamp_worker/pack` 控制网页编译、Giac 内存声明和缓存版本。`portable.text/packed/component/portable` 组装无依赖 HTML。`capture.chunk/png` 和 `icons.icon` 生成图像。`serve(port)` 仅提供回环 GET/HEAD。`web.store_file` 固定 ZIP 的条目元数据，`release.run/verify/source_archive/bundle` 运行验证、打包本仓库输入并写入校验清单。

`tests/host.mjs` 的 host/device 是 Node 下的同一套 Wasm 适配器。`tests/cases.mjs` 从任务目录读取示例，期望值仅供测试。`tests/arm_check.py` 的 start/check 读取半主机输出逐项断言。`tests/images.py` 的 validate_app/verify 离线核对镜像与加载器，`tests/browser.mjs` 的 create、desktop、mobile、small、layout、cancellation、offline、portable 覆盖浏览器和实际文件。详见[开发手册](DEVELOP.md)。
