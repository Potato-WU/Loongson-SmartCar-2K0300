# Loongson-SmartCar-2K0300

龙芯 **LS2K0300（久久派）** 智能驾驶竞赛小车完整软件工程（精简纯代码版）。整合了最终竞赛 C++17 控制源码、LoongArch64 / OpenCV 4.10 单文件交叉编译工程、板端部署环境自检工具、自动化契约测试与实车现场调参配置。

---

## 目录结构

```text
Loongson-SmartCar-2K0300/
├── 01_check_environment.sh          # 构建机依赖与交叉编译工具链检查
├── 02_build_opencv410.sh            # 交叉编译 OpenCV 4.10.0（仅编译必要模块）
├── 03_build_project.sh              # 单文件交叉编译 project/ 并校验 ELF/OpenCV 契约
├── build_all.sh                     # 一键检查环境并构建 output/smartcar
├── clean.sh                         # 清理工程构建产物（保留 OpenCV 4.10 编译缓存）
├── project/                         # 最终版智能车 C++17 核心工程源码与 CMakeLists.txt
├── toolchain/
│   ├── loongarch64-toolchain.cmake  # LoongArch64 CMake 交叉编译工具链配置
│   └── compat/limits.h              # Windows 交叉编译宿主兼容头文件
├── tools/
│   └── env_selftest/                # 独立无外设板端部署环境自检工具
├── configs/
│   ├── params_reference.sh          # 全量参数中文注释说明与参考模板
│   ├── commands_cheatsheet.md       # 板端连接、交叉编译与启动指令速查
│   ├── init_scripts/                # 巡线/舵机动态增强参数初始化脚本
│   └── presets/                     # 实车 Mode1 / Mode2 调参预设与运行时参数样例
├── tests/                           # 打包契约与自检模块自动化测试
└── docs/                            # 项目代码文档、OpenCV 编译指南与硬件排错 PDF
```

---

## 核心软件架构

- **主控制与任务调度 (`project/main.cpp`)**：整合图像采集、二值化巡线、定时避障、元素调试快照保存以及硬刹车停止控制。
- **赛段状态机 (`project/race_logic.hpp`, `project/race_logic.cpp`)**：实现 `WaitStart -> ToCrosswalk -> ToLight -> ToCenter -> ToFinish -> Finished` 赛段状态流转，串联发车、斑马线、红绿灯、十字路口与终点判停。
- **双圈定时斑马线逻辑 (`project/timed_crosswalk_logic.hpp`)**：支持第 1 圈与第 2 圈分别配置定时触发参数（`FirstCross` / `FirstGreenRelease` 两种第 2 圈计时起点模式），并配合 `requiresImmediateHardStop` 执行立即硬停控制。
- **视觉巡线与元素识别 (`project/imgProcess.cpp`, `project/element.cpp`, `project/servoControl.cpp`)**：支持双线巡线、单边补线与丢线保护，结合红绿灯、人行道、十字及终点线颜色/几何特征识别与动态舵机增益控制。
- **GPIO 可靠性修复 (`project/GPIO.cpp`)**：针对久久派 sysfs 导出异步创建 `gpioN/value` 节点的问题加入有限时间重试（`valueOpenAttempts` + `sleep_for`）及已导出状态（`EBUSY`）容错，并保证电机使能引脚 `GPIO(73)` 全工程唯一所有权。

---

## 交叉编译与板端部署

本仓库遵循“**纯代码仓库 + 外部工具链挂载**”方式，不包含大体积工具链与 OpenCV 源码包。在 Ubuntu / Linux 构建机上编译前，请先准备：

1. 将龙芯交叉编译工具链解压到 `toolchain/` 下，目录名匹配：
   `toolchain/loongson-gnu-toolchain-8.3-x86_64-loongarch64-linux-gnu-rc1.6/`
2. 将 OpenCV 4.10.0 源码解压到：
   `opencv/opencv-4.10.0/`

随后执行一键构建：

```bash
chmod +x *.sh
./build_all.sh
```

`03_build_project.sh` 会自动执行以下构建与二进制契约校验：
- 仅链接板端实际存在的 OpenCV 4.10 四个模块：`libopencv_core.so.410`、`libopencv_imgproc.so.410`、`libopencv_imgcodecs.so.410`、`libopencv_videoio.so.410`（禁止引入 `calib3d` 或 `.so.413`）。
- 强制 ELF64 LoongArch 架构，动态加载器为 `/lib64/ld.so.1`，且不包含构建机 `RPATH` / `RUNPATH`。
- 最终在 `output/` 下仅输出单一剥离符号后的可执行文件 `output/smartcar`，上传至开发板 `chmod +x smartcar && ./smartcar` 即可运行。

---

## 板端环境自检工具 (`tools/env_selftest/`)

用于在上车联调前安全验证“交叉编译 -> 上传 -> 动态加载 OpenCV 4.10 -> 读写配置 -> 内存图像 `cvtColor`”链路是否畅通。该程序**不链接硬件控制库，不访问 `/dev/` 或 `/sys/`**，未接外设也可运行，输出逐项 `[PASS]` / `[FAIL]` 及汇总 `SELFTEST_RESULT=PASS` 或 `SELFTEST_RESULT=FAIL`。详情见 [docs/board-environment-selftest-design.md](docs/board-environment-selftest-design.md)。

---

## 实车调参配置 (`configs/`)

- `configs/params_reference.sh`：全量运行时参数的中文注释说明与参考模板。
- `configs/presets/mode1_presets.txt`：Mode 1（`speed=12`）对应先左后右、先右后左及同侧不同工况的多组实车调参预设。
- `configs/presets/mode2_presets.txt`：Mode 2（`speed=9`）稳速工况对应多组实车调参预设。
- `configs/presets/mode2_runtime/`：Mode 2 单参数文件运行目录样例。
- `configs/init_scripts/`：双线容错、单线、舵机动态增益等专项参数初始化脚本。

---

## 自动化测试 (`tests/`)

可在宿主机构建或提交前运行静态契约与单元测试：

```bash
# 校验 CMake OpenCV 4.10 依赖、GPIO73 唯一性及构建脚本契约
python3 tests/test_package_contract.py --static-only

# 校验板端自检工具契约（无硬件依赖要求与必需检查项）
python3 tests/test_env_selftest_contract.py

# 使用宿主机 g++ 运行自检配置解析核心单元测试
python3 tests/test_env_selftest_core.py
```

---

## 仓库精简说明

为保持代码仓库轻量并遵守 GitHub 文件大小限制，原始教学/调试视频、交叉编译工具链压缩包、OpenCV 4.10.0 源码包、Linux 4.19 内核压缩包、预编译 ELF 二进制及含队伍信息的参赛提交材料均已排除，仅保留纯源码、编译脚本、自检测试、调参配置与通用技术文档。
