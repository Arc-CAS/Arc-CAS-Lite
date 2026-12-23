# 弧光 CAS Lite 开发记录与构建手册

## v0.0.7 · 2026-12-23

本仓库从空白固件工程开始，以 v0.0.7 作为首次实现的版本号。对照桌面产品的操作约定，中文目录和外壳保留原来的操作习惯，屏幕内部和计算管线用 C++ 重写。此前未在本分支发布的版本不补写历史。

- **核心**　`firmware/core` 是唯一交互模型。运算、自然书写、二维排版、主菜单、设置、帮助、历史、图形与表格不依赖 DOM。命令以静态插件装配，支持独立添加页面、运算和输入/显示端口。
- **计算**　设备端直接编译官方 KhiCAS 源码并连接其包内的多精度档案。网页端使用同作者的 Giac 1.9 WebAssembly。两者各有独立平台适配器，均运行真正的 Giac。没有实现备用求值器。有限小数作为十进制整数比传给引擎。符号、数域、作用域、初值、返回类型、数值近似和自定义函数捕获由固件协调。
- **功能**　7 类 81 个模板化任务，24 个自然书写图标，5 组 46 个科学常数，4 条实函数，160 行表格和 7 类拟合。模板示例只存参数。所有用户指令经过受限语法和参数检查。通用 PDE 求解不在本版引擎的支持清单中。
- **硬件**　采用 30–60 美元预算内的 Daisy Seed2 DFM 65 MB 版，配 ILI9341 和按键矩阵。`firmware/board` 提供片内启动、外部 Flash 加载器、存储映射和 RGB565 绘制，主应用不依赖外部 SDK。板卡版本、接线、内存、烧录与实际验收见[硬件指南](HARDWARE.md)。
- **APP**　`frontends/web` 是可移除的独立容器。可在网页、桌面、Android 浏览器中使用，支持新拟物面板、分离、仅屏幕和大屏 APP，包含会话恢复、离线静态缓存、小窗、取消与单文件导出。本版无专属原生安装包。
- **准确性**　Giac 的超越方程与多项式求根路径可能读取不同的精度选项。数值求根时同步设置求解上下文与初值精度，结束后恢复 12 位默认值。高精度十进制结果带入 Ans、M 或变量时，用 Giac 在有效位数范围内重新构造近似数。在 24 位精度下，数值求根得到的 √2 再平方减 2，实测残差约 3.31×10⁻²⁴。检测到的积分内部奇点需要逐段检验，避免把主值当作普通积分。
- **验证**　同一批运算分别在官方网页 Giac 和 Cortex-M7 裸机测试镜像上执行。引导、模板、角度、长整数、奇点、微分方程、图形、表格、恢复和浏览器交互均有本地回归入口。

### 同版交互与排版调整

- **历史和输入**　把按占屏比例分配输入框和记录高度的实现改为按数学轴测量。普通输入字号 18，记录原式 15，结果 17。320×240 下普通输入框 34 像素，分数约 56 像素，定积分约 80 像素，二阶导数约 68 像素，求和约 72 像素。嵌套公式以实际高度为准。超高公式按光标滚动，详情可以纵向和横向移动。历史按完整记录定位，剩余位置足够时才补上再前一条完整结果。
- **触摸**　软键的绘制边界小于命中边界。320×240 设备可见键高 26 像素，命中高 32 像素。390 像素宽的手机竖屏 APP 对应 32 与 40 像素。高 DPI 只改变绘图采样清晰度，普通历史的字号不随窗口放大。短记录在 320×240 为 3 轮，390×844 键盘展开和折叠分别为 6 与 12 轮，1280×960 键盘折叠为 14 轮。
- **资源预算**　仅排版可见历史及最多一条补充结果。底部未选中状态缓存最多 256 条绘图命令和 40 个热区，尺寸、结果模式和预览变化都会失效。F5 列表按可见索引读取，不复制整个历史。ARM 测试的连续短算式界面从空框输入数字 1，脏区传输 3,096 个像素，约为整帧的 4.0%。相同帧再次呈现不传输像素。该数据是仿真得到的更新面积，不能外推实板帧率。
- **常数与设置**　增加 scientific-constants 子页插件、双栏焦点和带单位的常数选择。设置把名称、当前值和图标分开绘制。离散设置均由 choices 子页面提交，数字精度采用预设档位，capacity 管理容量草稿和缩减确认。旧快照可缺省末尾的低功耗开关，原来的中间精度值按实际值追加到选项。F6 在 APP 打开系统键盘设置。低功耗模式只下调绘图采样与外壳渲染开销。
- **验证**　当前 `npm test` 共 47 组。`tests/layout.test.mjs` 检查公式轴线、分数和上下限净空、按钮外缘、方向键与触控、混合高度历史、列焦点、设置对齐和保存/取消。浏览器 layout 用同一组输入检查三档屏幕和折叠行为。ARM 通过矩阵按键验证设置选择、取消及 50 位显示。图像见 `docs/images`。

### 同版自然书写、参数编号与目录层级

- **公式**　`presentation.cpp` 按一条结果的范围分配显示编号，保留用户标识，单独解释结果中的逻辑连接和分段参数位置。`math_layout.cpp` 按相邻数学对象选择留白、中点或乘号。上下标、导数撇号、单侧极限、比较符、向量分隔、方程组变量和物理常数在显示层排版。显示字符串不作为 Giac 请求或会话值。
- **编辑**　`Editor::operandStart` 将变量名中的数字和下划线作为整体选入底数或分子，数字系数与科学计数法的指数按输入边界区分。保留原有显式选区优先级和撤销流程。没有修改 Giac、指令转换、求值或存储格式。
- **列表**　普通屏幕主标题 14 像素，说明 11 像素。大屏 APP 对应 15 和 12 像素。选中与未选中的主标题均加粗。点阵屏在字形单元内加深相邻像素，说明使用较浅灰色。无说明的行垂直居中，右对齐的设置值保留强调色。
- **验证**　测试同时核对绘制命令、实际求值、原始答案和重新打开后的显示。浏览器任务 `notation` 覆盖输入、详情、滚动、历史清空及变量幂。Cortex-M7 测试验证实际按键和字形位置，并采集运算、变量及下标界面。

## 每轮开发流程

1. 按根目录 `AGENTS.md` 调用 `arc_guard`。不支持自定义 agent 的客户端先按 `tools/对照员.md` 在只读角色运行 `node tools/guard.mjs`，核对相关实现与测试。该角色是唯一可以索引参考仓库的角色。它不得在参考仓库运行应用、测试、安装或写文件。普通构建、部署、测试和二次开发资料都只依赖本仓库。
2. 记录相关数学约定和交互，选取 Giac 现有接口。禁止新增自制求值、统计求解或数值积分算法。若需引入 Giac 以外的第三方库，先向开发者说明并等明确决定。测试工具、编译器及静态字形均不作为额外数学引擎。
3. 实现功能后更新 `README.md`、本文件、`STRUCTURE.md` 和 `PLUGINS.md`。新增硬件还要更新 `HARDWARE.md`。版本变化同时改 package.json、Version 常量、关于页、打包文件名、校验脚本和缓存前缀。
4. 运行与变更有关的 C++/Wasm、ARM 和浏览器测试。涉及显示时看实际帧，涉及板端启动和外设时另做实板测试。记录运行版本、硬件条件、未覆盖范围和实际测量，避免把预留容量写成使用量。

## 工具与输入

构建脚本使用 Python **3.11+** 标准库，工作目录为项目根。运行现成 APP 只需要浏览器，预览源码可用 Node.js。无运行时 npm 或 pip 依赖。

| 项目 | 本轮使用版本或位置 | 用途 |
| --- | --- | --- |
| Python | 3.12 | 解包、调用工具链、镜像与网页打包 |
| Node.js | 24.15，建议 22.17+ | 静态服务、原生测试运行器、浏览器测试 |
| [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) | 13.3.Rel1，arm-none-eabi | Cortex-M7 编译器、标准 C/C++ 运行时及链接工具 |
| [Zig](https://ziglang.org/download/) | 0.13.0 | 内含 Clang、wasm-ld、libc++ 和 WASI C 运行时，用于网页固件 |
| [QEMU](https://www.qemu.org/docs/master/system/arm/mps2.html) | xPack 9.2.4-1 | `mps2-an500`，执行 Cortex-M7 裸机测试 |
| Playwright | 本机已有的开发工具 | 只用于浏览器交互，项目不引入运行依赖 |

把 Arm 工具的 bin 目录与 zig、qemu-system-arm 放进 PATH。也可以在项目 `.cache` 解压，目录分别匹配 `arm-gnu-toolchain-*/bin`、`zig-*/zig.exe`、`xpack-qemu-arm-*/bin/qemu-system-arm.exe`。如工具放在其他位置，可显式设置环境变量。

```powershell
$env:ARM_PREFIX = 'D:\toolchains\arm\bin\arm-none-eabi-'
$env:ZIG = 'D:\toolchains\zig\zig.exe'
$env:QEMU_ARM = 'D:\toolchains\qemu\bin\qemu-system-arm.exe'
$env:ARC_JOBS = '6'
$env:ARC_OFFLINE = '1'
```

`ARM_PREFIX` 是含尾部短横的工具前缀，`ZIG` 和 `QEMU_ARM` 是可执行文件路径。默认并行编译 6 个源文件，内存有限时将 `ARC_JOBS` 调至 2。Linux/macOS 可用 `export` 设置同名变量，并将示例中的 python 换为 python3。首次工具准备完成后，项目自带构建输入，设置 `ARC_OFFLINE=1` 可禁用下载回退。

### 数据来源和可复现性

| 输入 | SHA-256 |
| --- | --- |
| [官方 KhiCAS 归档](https://www-fourier.univ-grenoble-alpes.fr/~parisse/numworks/khib.tgz) | `e10280b880e80aebb339be0cbfc93284080740b888dd72c57cf4ac54ee21e512` |
| 固件构建子集 `firmware/vendor/khib-source.tgz` | `1c8adb5e04c522b7b60ae1ab0c606b53c2aea6ff4330dab5acd5a8caa17b16b7` |
| [GNU Unifont 16.0.04 HEX](https://unifoundry.com/pub/unifont/unifont-16.0.04/font-builds/unifont-16.0.04.hex.gz) | `f9c8c7802453f47be02677176aeac2342ee96d354fad7a26cedcce48e68e1d9f` |
| [官方 Giac 网页单文件](https://www-fourier.univ-grenoble-alpes.fr/~parisse/giac/giacwasm.js) | `96cbb37bfe1060ffd9a56f72ab1cc61cf2400577ca9bb13e0992e03f603da378` |
| 原始 Wasm 负载 | `5313f3078993084d8d59e4c0da5b49d42a88f1afd61822d7ed2c01f1f171828e` |
| Lite 的 Giac Wasm | `f1d65709bf53048f2d4d32f29f2dee6aa4c0b5ad79d3d22f683cdbfb0a3ac389` |
| Lite 的 Giac 加载器 | `93f6374251966f27c03b169789a2f18b9db80614a3d0eb08ead7db29fec224e0` |

**原生引擎**　`tools/vendor.py` 从核验过的官方归档按白名单选取 48 个计算源文件、kadd、kdisplay、头文件、stdstream、Makefile.ab 和三个包内 ARM 数值档案。保留源文件原始署名，不打包设备 ROM、原系统启动代码、MicroPython 或其他语言运行时。日常编译直接用子集。重新生成需要把原归档放入 `.cache/khib.tgz`，或在允许联网的环境运行 `python -B tools/vendor.py`。上游同名文件可能被更新，摘要不匹配即停止，不应绕过检查。

`tools/assets.py` 在 `build/upstream/khib` 内处理系统特性、禁用不可用的本地化及 OS 服务、选择 Giac 通用浮点格式器并将局部词法缓冲从 4096 调为 65536+256 字节。没有改动上游数学算法。`tools/arm.py` 只抽出 kdisplay 里的 Logo 内建定义以满足静态词法表，无旧设备交互入口。设备名称宏是 KhiCAS 的条件编译选项。GMP 6.2.1、MPFR 4.1.0、MPFI 1.5.4 仅为官方 KhiCAS 包自带的内部依赖。编译与链接使用同一浮点 ABI `-mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard`，不启用 fast-math。项目代码禁用异常和 RTTI，Giac 因使用 dynamic_cast 保留 RTTI。

**网页引擎**　`tools/web.py` 只提取 Giac 内嵌资源，给加载器加局部工厂作用域，针对锁定的二进制只修改 `env.memory` 导入的最小/最大页数，从 4096 页改为 1024 页，64 KiB 一页。其余指令及数学数据不变。`bridge.js` 传入对应 64 MiB 线性内存。运行时读取该版本 Emscripten 的堆顶位置，在越过 24 MiB 后于两次请求之间替换实例，保留编译模块。`reconnect` 重新应用数域和假设，已保存变量由固件使用。更换上游时必须同时核对加载器、导入、堆顶地址、引擎精度、版本、两端命令表和回归结果。64 MiB 是 Giac 线性内存预算，不包含 Worker、JS、代码、固件 Wasm 或浏览器自身开销。

**许可与发布**　项目按根目录 GPLv3 提供，上游文件保留各自的授权。`firmware/licenses` 与 `frontends/web/licenses` 存放版权说明、运行时、字体和数学依赖许可。设备工程自带可编译的 Giac 源码子集。官方网页二进制与三份上游 ARM 静态档案按发行原件使用，未独立复原它们的完整上游构建环境。外部公开分发前要核对所选构建的对应源码与再分发要求，并随成品提供适用的源码和许可。网址只是来源记录，不能代替对应源码。此轮只在本地生成文件。

## 编译和运行

```sh
# 从现有网页资源直接运行
node tools/serve.mjs

# 另一个终端编译网页固件、刷新静态缓存版本并生成静态 ZIP 和离线 HTML
python -B -X utf8 tools/web.py

# 单独编译 STM32 目标
python -B -X utf8 tools/arm.py
python -B -X utf8 tests/images.py
```

`tools/web.py build` 只编译固件、校验引擎并生成缓存版本。`tools/web.py pack` 只对已有资源打包。`tools/icons.py` 用于重新生成 PWA 图标。`tools/arm.py library` 单独构建 Giac 静态库。`.cache` 与 `build` 为本地缓存，编译命令、编译器版本、输入及头文件摘要参与增量判断。编译错误保留在 `build/giac-arm/*.log`、`build/seed2/*.log` 或 `build/mps2/*.log`。

`arm.py` 为每个项目源文件生成 `.su` 栈使用记录，映射见 `build/seed2/seed2.map`。链接脚本对 ROM、DTCM、堆栈分区做边界检查。`tests/images.py` 核对应用头、加和、MSP、Reset 位置、加载器函数和分区描述，以及修改 6 个位置后拒绝启动的离线检查。不会连接或写入开发板。

### 回归测试

```sh
# 验证网页固件、真实 Giac、自然编辑、插件、图形和统计
npm test

# 构建并运行裸机 Cortex-M7 变体，附 RGB565 屏幕截图
python -B -X utf8 tools/arm.py test
python -B -X utf8 tests/arm_check.py

# 浏览器测试仅在本地有 Playwright 开发工具时执行
npm run test:browser
```

浏览器测试读取 `PLAYWRIGHT_MODULE`（例如本地 Playwright 的 file URL）或已安装的 `playwright` 模块，`CHAT_TEST_BROWSER` 可指向已有浏览器可执行文件。`BROWSER` 支持 chromium、firefox、webkit。`ONLY` 为逗号分隔的任务名，选择 desktop、mobile、small、layout、notation、cancellation、offline、portable。offline 会关闭本次测试的临时回环服务器，必须在需要 HTTP 的其他任务之后运行。portable 打开已生成的 `dist/Arc-Lite-v0.0.7.html`。测试使用浏览器独立上下文，不读取用户浏览器档案。

```powershell
$env:BROWSER = 'chromium'
$env:ONLY = 'desktop,mobile,small,layout,notation,cancellation,offline,portable'
npm run test:browser
```

- `tests/engine.test.mjs` 在真实引擎上验证精确数值、代数、微积分、常微分方程残差、初值、主分支、角度、六种假设、精度和异常。`tests/codata.json` 从 NIST 的 CODATA 2022 数值另行摘录，对照全部 46 项，定义值中的省略号按公开有效位数设容差。
- `tests/editor.test.mjs` 逐项操作目录全部 81 个任务、24 个模板、输入层、矩阵增删、参数省略与状态恢复。受限语法、未评估表达式、容量失败、触摸和上次精确结果须同时检查。
- `tests/presentation.test.mjs` 逐槽填写全部结构模板并核对 81 个任务的原式和结果。另检查常数符号、局部编号、同名变量、列表文字层级、光标、剪贴板和会话，验证浏览与切换显示没有重新调用引擎。
- `tests/graph.test.mjs` 验证 4 条曲线、缩放、追踪、极点、切点、重合、单双交点、角度制和分析作用域。`tests/sheet.test.mjs` 验证 20 组固定种子的加权随机数据与逐次展开的均值、方差、协方差和四分位数，覆盖 7 个模型、引用、错误、单样本和 10,000 总频数。
- `tests/arm.cpp` 与 `tests/arm_check.py` 在 [QEMU MPS2-AN500](https://www.qemu.org/docs/master/system/arm/mps2.html) 上运行相同核心与原生 Giac，比较 81 个示例，检查错误与状态、46 个常数、图形、10 份统计报告、160 行频数公式、插件和会话。启用 semihosting 仅用于本地编译的测试程序，设备固件不含该通道。`tools/capture.py` 从 22 个真实帧生成 `build/preview.png`，必要时同步至 `docs/images/firmware.png`。
- `tests/browser.mjs` 访问同源临时服务器，验证桌面面板、触控横竖屏、默认和禁用统计、会话恢复、取消未提交的实际运算、离线重载和独立文件。图像在 `build/browser-<引擎>/`。每次涉及 UI 都需要人工核对模板、光标、截断和按键遮挡。

### 本地交付

先执行上述两端编译、仿真与浏览器测试，再运行下列命令。

```sh
python -B -X utf8 tools/release.py
```

该命令检查 README 和开发文档本地链接、版本、锁定的 Giac 摘要及当前编译产物，再次运行数学和 ARM 测试。生成 `dist/Arc-Lite-v0.0.7-source.zip`、`dist/Arc-Lite-v0.0.7-firmware.zip`、`dist/Arc-Lite-v0.0.7-web.zip`、`dist/Arc-Lite-v0.0.7.html` 与 `dist/SHA256SUMS.txt`。源码包包含本仓库的离线构建输入与文档，不包含本机工具链或历史数据。各 ZIP 统一条目顺序与时间戳，便于按相同输入复核。两个 BIN 和 `.stldr` 同时保留。工作目录外不会上传任何文件。

## 容量与已知限制

- 基准为 400 MHz 的 STM32H750 设计配置。外部 Flash 为 8 MiB，前 256 KiB 不擦写，应用分区上限 8,126,464 字节，含 16 字节头。本构建应用包 4,718,952 字节（占 58.07%），启动程序 1,618 字节，静态数据 17,040 字节，LCD 双缓冲 300 KiB。另留 8 MiB 共享堆与 512 KiB 主栈。精确字节数以当前 `arm.py` 输出和 `tests/images.py` 为准。
- 本轮 Cortex-M7 仿真主栈最高 78,108 字节，堆申请峰值 249,856 字节。主栈用启动时哨兵扫描，堆按 Newlib `_sbrk` 最高地址记录，包括分配器未归还的空闲块。此测量只适用于测试集，不是任意输入上限。仿真器不模拟 Seed2 DFM 外设和总线速度。真实冷启动、按键延迟、运算时间、功耗及峰值仍待硬件测量。
- 用户输入最多 4096 UTF-8 字节、语法树 1024 节点、括号或幂嵌套 32 层，内部转译深度 96。Giac 指令 65536 字节，单次可保存结果 8192 字节。矩阵 12×12，向量 160 项，绑定变量列表 8 个，求导与级数 30 阶，阶乘参数 1000 以内。复杂求解仍可能达到 Giac 内部资源上限。设备端中断为协作式，耗尽内存等异常可能需复位。
- 原式与精确结果一致时可自动显示小数。只有手动明确的近似调用或数值算法会把近似数放进 Ans。现有精确/近似双值只选展示，不重放带副作用的表达式。数学结果的格式、解的顺序、分支、多值和定义域可能与其他 CAS 不同。用户应结合原定义域核验，图形数值搜索可能漏解。
- 完整统计表、复杂符号值和大频数的组合可能超过请求容量。表格撤销保留最近 30 次且总预算 512 KiB，公式撤销为 60 步且单向预算 64 KiB。工作表行数、引用层数和总文本容量均有限制。
- 本版优先保证可脱离主机运行的固件。原生 APK、原生桌面安装程序、跨机同步、板端掉电持久化及任意偏微分方程求解均未提供。主仓库没有被当成本仓库的构建输入。
