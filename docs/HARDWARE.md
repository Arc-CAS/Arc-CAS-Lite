# v0.0.7 手持样机与烧录

## 采购基准

基准为 **Daisy Seed2 DFM Rev5，65 MB 版，STM32H750 系列**。板载 16 MHz 晶振、约 1 MiB 片内 SRAM、128 KiB 片内 Flash、64 MiB 外部 SDRAM 和 8 MiB IS25LP064A。选购时必须核实具体变体。1 MB 版缺少本固件使用的 SDRAM。其他 STM32H7 板即使处理器相同也可能有不同的存储型号、时钟和复用引脚。

2026-12-23 查询的公开美元标价如下。只把板卡作为 30–60 美元的选型基准，其他采购项独立列出。

| 部件 | 数量 | 参考金额及来源 |
| --- | ---: | --- |
| [Daisy Seed2 DFM](https://daisy.audio/products/daisy-seed2-dfm)，65 MB | 1 | [官方单价 $34.99](https://daisy.audio/blogs/blog/an-update-on-pricing) |
| [MSP2401，2.4 英寸 ILI9341 SPI 彩屏](https://www.ronboe.com/shop/msp2401/) | 1 | $4.00，按该网页的单件规格报价 |
| [6×6 常开轻触开关 C53431127](https://www.lcsc.com/product-detail/C53431127.html) | 用 56 个 | 100 个一档参考 $3.09 |
| PCB、键帽、电源、外壳、调试器 | 按样机需要 | 未计入 |

采购前三项按一块板、一块屏、一包百颗开关估算约 **$42.08**，不含税费、运输、背光限流和其他部件。价格会变动。矩阵采用单键扫描，SHIFT、ALPHA 先按后放，不要求双键同时闭合。

## 接线

核对 [Seed2 DFM 官方引脚图](https://daisy.nyc3.cdn.digitaloceanspaces.com/products/seed2-dfm/seed2_dfm_pinout.pdf)、[Rev5 原理图](https://daisy.nyc3.cdn.digitaloceanspaces.com/products/seed2-dfm/ES_Daisy_Seed2_DFM_Rev5-REDUCED.pdf) 与 [STM32H750 寄存器手册 RM0433](https://www.st.com/resource/en/reference_manual/dm00314099-stm32h742-stm32h743753-and-stm32h750-value-line-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)。D 编号表示板卡数字引脚名，P 编号表示芯片 GPIO。接线前断电。屏幕信号使用 3.3 V 逻辑，模块供电与背光电流按实际模组规格处理，所有模块共地，避免从 GPIO 给背光直接供电。

| 屏幕信号 | Seed | MCU | 设置 |
| --- | --- | --- | --- |
| SCK / CLK | D8 | PG11 | SPI1 SCK，AF5 |
| SDI / MOSI | D10 | PB5 | SPI1 MOSI，AF5 |
| CS | D7 | PG10 | GPIO，低有效 |
| DC / RS | D11 | PB8 | 命令低、数据高 |
| RESET | D12 | PB9 | 低有效 |
| SDO / MISO | 不接 | — | 固件只写屏幕 |
| GND | DGND | — | 公共参考地 |

显示控制器按横屏 320×240、RGB565、四线 SPI 方式使用，`MADCTL=0x28`，`COLMOD=0x55`。芯片和面板装配方向不同可能需要更换行列镜像或 BGR 位。无触摸屏也能使用全部设备功能。键盘引脚保持和 LCD、FMC、QSPI、SWD 分离。

| 行 | Seed / MCU | C0 | C1 | C2 | C3 | C4 | C5 | C6 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R0 | D13 / PB6 | F1 | F2 | F3 | F4 | F5 | F6 | MENU |
| R1 | D14 / PB7 | SHIFT | OPTN | VARS | ↑ | ALPHA | 编辑 | EXIT |
| R2 | D16 / PA3 | x² | xⁿ | ← | OK | → | S⇔D | ↓ |
| R3 | D17 / PB1 | x | log | ln | sin | cos | tan | 分数 |
| R4 | D18 / PA7 | ( | ) | , | = | 分号 | DEL | AC |
| R5 | D19 / PA6 | 7 | 8 | 9 | × | ÷ | 下一项 | 模板 |
| R6 | D20 / PC1 | 4 | 5 | 6 | + | − | 撇号 | Ans |
| R7 | D21 / PC4 | 1 | 2 | 3 | 0 | . | ×10ⁿ | EXE |

C0–C6 依次为 **D0/PB12、D1/PC11、D2/PC10、D3/PC9、D4/PC8、D5/PD2、D6/PC12**。每个常开开关连接对应行与列。列内部上拉，行开漏，扫描时只拉低当前行。消抖 16 ms，方向键与 DEL 在 430 ms 后每 95 ms 连发。多个同时闭合的读数会被舍弃。物理键完整主/副/字母层见 `firmware/board/keys.hpp`。本板没有占用 D15/PC0。

### 内部资源

- `boot.cpp` 用 LDO、VOS1 和 16 MHz HSE，PLL1 的 M、N、P、Q 依次为 4、200、2、10。设计时钟为 CPU 400 MHz、HCLK 200 MHz、四组 APB 100 MHz、SPI1 内核 80 MHz。SPI1 再除 8，屏幕时钟 10 MHz。尚未示波实测。
- FMC Bank 1，32 位，9 位列地址、13 位行地址、4 个内部 Bank、CAS 3、SDCLK 100 MHz。使用 PD0/1/8–10/14/15、PE0/1/7–15、PF0–5/11–15、PG0–2/4/5/8/15、PH2/3/5/8–15、PI0–7/9/10，均为 AF12。SDNWE 使用 PH5。时序参考[板卡 SDRAM 实现](https://github.com/daisyaudio/libDaisy/blob/master/src/dev/sdram.cpp)，未链接该 SDK。
- QUADSPI 使用 PF10/AF9 时钟，PG6/AF10 片选，PF8/PF9 为 IO0/1，PF7/PF6 为 IO2/3。用 JEDEC `9D 60 17` 核对型号。正常上电只读，按照 [IS25LP064A 数据手册](https://www.issi.com/WW/pdf/25LP064A.pdf) 使用 `0x0B`、24 位地址、8 个等待周期和单线数据，无需设置四线使能位。
- 启动程序配置 MPU 与缓存。内部启动先用 DTCM 栈，应用进入 AXI SRAM 栈，C++ 构造之前初始化数据段和清空 BSS。SysTick 为 1 ms。计算期间每 16 ms 检查 EXIT 与 18 秒预算，接入 Giac 的协作式中断检查。无硬件强制抢占，极端问题可能延迟退出。

## 文件与存储布局

执行 `python -B -X utf8 tools/arm.py`。设备侧只烧录两个 BIN。`.stldr` 在调试期间由主机加载至目标 SRAM，属于主机编程工具。实板运行不依赖 PC、浏览器、Daisy OS、第三方引导程序或外部计算服务。

| 文件或分区 | 地址 | 说明 |
| --- | --- | --- |
| `dist/Arc-Lite-v0.0.7-boot.bin` | `0x08000000` | 片内启动，128 KiB 上限。会替换原有启动程序 |
| 外部 Flash 保留区 | `0x90000000–0x9003FFFF` | 前 256 KiB，加载器不接受该范围的写入 |
| `dist/Arc-Lite-v0.0.7-seed2.bin` | `0x90040000` | 7.75 MiB 上限，含 16 字节头和应用 |
| `dist/Arc-Seed2-IS25LP064A.stldr` | 工具加载 | STM32CubeProgrammer 外部加载器，124 个 64 KiB 扇区，256 字节页，逐页回读 |
| 应用向量及代码 | `0xC0000000` | Boot 复制应用到 SDRAM 后启动，指令缓存开启 |
| 应用全局数据 | `0x20000000` | 片内 DTCM 128 KiB |
| 主栈 | `0x24000000–0x2407FFFF` | 512 KiB，初始 MSP 为 `0x24080000` |
| 共享动态堆 | `0xC0800000–0xC0FFFFFF` | 8 MiB，Giac、新建对象与 UI 共用。其余 SDRAM 留给扩展 |
| LCD 缓冲 | `0xC1000000` 起 | 两块 153,600 字节 RGB565 帧，按 8 行比较，局部发送 |

应用头的四个小端 32 位字依次为 `ARC7`、补齐至 4 字节的负载长度、负载所有小端 32 位字的模 2³² 加和、长度按位取反。启动时校验长度、加和、栈顶和 Thumb 入口。此检查用于发现错包或传输损坏，不提供签名认证。此应用包带专用头，**不兼容 Daisy 官方 BOOT_QSPI 的裸向量格式**。

## 首次烧录与验证

本仓库已完成离线编译、链接分区检查、镜像校验和通用 Cortex-M7 仿真。没有执行过真板擦写。以下为目标硬件联调流程。先确认板号和存储芯片，备份原片内及外部 Flash。不得在无法恢复原板程序的设备上直接试写。

1. 安装 STM32CubeProgrammer 并准备 ST-LINK，连接 SWDIO、SWCLK、GND、目标电压参考，建议同时连接 NRST。参考 [STM32CubeProgrammer 手册](https://www.st.com/resource/en/user_manual/dm00403500-stm32cubeprogrammer-stmicroelectronics.pdf)。
2. 从 Lite 根目录先运行 `python -B -X utf8 tests/images.py`，检查文件头、向量、Flash 范围、加载器符号。需要仿真时另执行开发文档中的 ARM 测试。
3. 选 SWD 及硬件复位下连接，读取芯片 ID。选择本版 `.stldr`，确认枚举的外存起点为 `0x90040000`、容量为 `0x7C0000`。若检测失败，停止写入并检查 JEDEC ID、板卡版本和接线。禁止跳过型号检查。
4. 在外部编程页面选择 `seed2.bin`，开始地址填 `0x90040000`，只擦写覆盖的扇区。加载器内置页回读。再用工具的 Read 功能读出相同长度并对照原文件。确认一致后再将 `boot.bin` 编程至片内 `0x08000000` 并验证。不要把两个文件直接拼接或以相同地址写入。
5. 断开编程状态，正常复位。调试符号位于 `build/seed2/boot.elf` 与 `build/seed2/seed2.elf`。预期先到 `Boot`，再进入 `Reset_Handler`、`firmwareMain`。若前者未跳转，检查 HSE、FMC 地址线测试、Flash ID、镜像头及 MSP。若已进应用后暂停，可通过 SWD 读取 `0x2001FFFC`，固件异常码高位为 `0xA7C0`，低位 1 表示异常入口，3/4 表示运行时退出或纯虚调用，6 表示插件装配失败，8/9 表示屏幕 SPI 超时。
6. 用逻辑分析仪确认 LCD 复位、`0x11`、`0x29`、窗口写入和 RGB 顺序，逐键验证 56 个位置、短按连发、SHIFT 和 ALPHA。核对下面的仿真参考画面。记录冷启动、按键到首帧、4 曲线重绘、求解、内存高水位、EXIT 取消和待机功耗。至少覆盖 `0.1+0.2`、`diff(x^3,x)`、`ode(y''+y=0,y,x,0,1)`、`int(1/x,x,-1,1)`、带频数统计与七类回归。

![来自 Cortex-M7 仿真器的二十二个 320×240 RGB565 屏幕](images/firmware.png)

## 更换硬件

在 `firmware/board` 新建端口，保留 `platformInit`、`firmwareMain`、`SysTick_Handler`、`platformFault`、`arcMilliseconds` 与 `arcCancelled`。按板卡重新编写启动、存储映射和键盘/显示驱动，使用 `App::init` 注册 Giac 以及 `App::install` 安装面板插件。内存不足时先从降低缓存、曲线采样数与历史容量入手，不要把精确值替换为屏幕小数。如果屏幕尺寸不同，给 `App::paint` 传入新尺寸，并让驱动只在裁剪区写像素。更换存储器须同步修改 Boot、加载器、链接脚本、镜像检查和接线文档。
