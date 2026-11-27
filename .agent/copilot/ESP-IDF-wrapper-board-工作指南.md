# ESP-IDF wrapper / board 工程工作指南

## 1. 工程用途

本仓库用于开发并集成 `components/` 下的两个 ESP-IDF 组件：

- `nix-wrapper-esp-idf`：通用 ESP-IDF 封装、中间件和可复用设备驱动。
- `nix-board-esp-idf`：具体开发板的 BSP 与外设编排，依赖 wrapper。

根目录的 `main/` 是集成入口和板级验证程序，不是本仓库主要的产品功能层。修改它时应以验证 wrapper / board 的集成为目的，避免把板级实现或通用驱动逻辑放进 `main/`。

## 2. 目录与依赖边界

```text
.
├── components/
│   ├── nix-wrapper-esp-idf/  # 通用封装、设备驱动
│   └── nix-board-esp-idf/    # 板级 BSP、引脚与初始化编排
├── main/                     # 集成/冒烟验证入口
├── doc/                      # 硬件参考资料
├── sdkconfig.defaults        # 默认板卡、分区与芯片配置
└── .agent/copilot/           # 工程工作指南与架构分析
```

组件目录是独立 Git 子模块，根仓库记录的是各子模块的固定提交。改动组件源码时，先确认并查看子模块自己的分支和工作区状态；不要把子模块当作根仓库中的普通目录。

若刚克隆后组件目录为空或 `git submodule status` 行首为 `-`，按根仓库记录的提交初始化：

```sh
git submodule update --init --recursive
```

初始化后再次检查根仓库与两个子模块的状态。不要为了“拿到最新代码”直接移动子模块版本；根仓库锁定的提交是当前工程集成基线。

依赖方向保持单向：

```text
main / app → board → wrapper
                   ├─ local     ESP-IDF 基础能力封装
                   ├─ registry  ESP Component Registry 中间件封装
                   └─ device    可复用芯片/模块驱动
```

- **wrapper** 应尽量保持板卡无关，负责复用的基础能力、设备驱动和通用封装。
- **device** 是可组合的设备零件。不要仅因驱动名称包含厂商或板卡名，就把它归入 board；判断标准是它能否独立注入总线/底层设备并复用。
- **board** 负责特定板卡的引脚、上电顺序、总线和设备实例化，以及对上层提供的板级接口。
- 不要让 wrapper 反向依赖 board，也不要让通用驱动依赖具体板级单例。新增组件依赖时，在对应组件的 `idf_component.yml` / `CMakeLists.txt` 中显式维护。

更详细的分层分析、依赖风险与历史决策见 [nix-wrapper-esp-idf 架构分析与 board 拆分评估](./nix-wrapper-esp-idf-架构分析与board拆分评估.md)。

## 3. ESP-IDF 环境

ESP-IDF 安装由 **EIM（Espressif Installation Manager）** 管理。使用当前工作区在 EIM / ESP-IDF VS Code 扩展中选择的安装和工具链；不要混用另一套 IDF、Python 环境或 Windows 工具链。

当前仓库的 VS Code 设置记录：

- `idf.currentSetup`: `/home/nix/.espressif/v6.0.1/esp-idf`
- `idf.port`: `/dev/ttyACM0`
- `idf.flashType`: `UART`

这些是当前开发环境的设置，不保证适用于其他机器或安装。切换 EIM 安装后，确认 VS Code 选择的 setup 与终端实际使用的 `IDF_PATH` / `idf.py` 一致。本工作区运行在 WSL/Linux 时，构建和烧录应使用该 Linux 环境可访问的 IDF、Python、编译器及串口设备；不要把 Windows 路径或 Windows 可执行文件当作 WSL 工具链。

组件的 IDF 版本约束以当前子模块的 `idf_component.yml` 为准，选择同时满足所有参与构建组件要求的版本。已有架构记录中 wrapper 的最低要求为 IDF `5.5.4`；若 manifest 已更新，以 manifest 为准。修改/升级 IDF 版本后，必须重新配置并完整构建验证。

构建前可在已选定的 IDF 终端确认：

```sh
echo "$IDF_PATH"
idf.py --version
```

## 4. 常用开发与验证流程

从仓库根目录执行以下操作：

1. 检查根仓库和子模块状态，确认目标板卡、IDF setup 与串口。
2. 在职责所属的子模块中做最小改动；涉及组件 API 时，同时检查其 board / `main` 调用方。
3. 只在组件依赖、Kconfig 或 CMake 配置变化时重新配置；每次代码改动至少构建一次集成工程。
4. 确认硬件连接、串口和目标板卡无误后再烧录；没有硬件验证时，明确记录只完成了编译验证。

常用命令：

```sh
# 初次配置或依赖/Kconfig/CMake 变化后
idf.py reconfigure

# 集成构建
idf.py build

# 连接设备并烧录、打开串口监视器（先核对端口）
idf.py -p /dev/ttyACM0 flash monitor
```

本工程默认配置面向 LilyGo T-Lora Pager / ESP32-S3，使用自定义分区表和 16 MB Flash；依据 `sdkconfig.defaults`、板级 Kconfig 与硬件文档确认目标。切换 target 或板卡配置属于可能重置/改变 `sdkconfig` 的操作，不要作为例行步骤执行。

构建产物（如 `build/`、`sdkconfig`、`managed_components/` 和 `dependencies.lock`）由工程生成且已忽略，不要手工把生成目录当作源码提交。新增/升级 Registry 依赖时，修改对应 manifest，并通过 IDF Component Manager 重新解析和构建。

## 5. 编码与硬件注意事项

- 延续相邻代码的 C++ / ESP-IDF 风格和公开 API 命名；当前 IntelliSense 配置使用 GNU C++17。
- 优先复用已有的 logger、总线、设备封装和初始化模式；避免重复实现 IDF 配置逻辑。
- board 改动需核对 `doc/t-lorapager.md` 与原理图，尤其是 GPIO 复用、极性、供电/复位顺序及板载外设占用；不要仅凭芯片默认引脚推断板级连线。
- 修改设备初始化顺序、任务、IRQ 或电源控制时，检查启动依赖、错误日志、资源释放和并发访问；不要在高频循环中无延迟轮询。
- CMake 的源文件和 `REQUIRES` 必须一致：头文件包含的组件要有明确依赖，不能依赖偶然的传递依赖。条件编译需要保证所有 translation unit 对同一 API 看到一致定义，避免以 `__has_include` 造成不同 TU 的类定义分裂。
- 修改组件公开 API、Kconfig 选项、依赖清单或板级配置时，更新相应说明，并用根工程做集成构建。

硬件引脚和器件信息以 [T-LoraPager 开发参考](../../doc/t-lorapager.md) 及其原理图为准；该参考中的板卡信息只适用于对应硬件版本。

## 6. Git 与交付边界

- 开始前检查 `git status --short --branch`，并分别检查两个子模块的分支与工作区；保留与本任务无关的既有改动。
- 根仓库和每个子模块都是独立 Git 仓库。组件内容的改动属于相应子模块；根仓库中的子模块指针变化代表集成版本变化。
- 不要在没有明确要求时提交、推送、切换子模块指针或更新远端版本。
- 完成时说明改动位于 wrapper 还是 board、验证过的 IDF 版本/目标，以及构建或硬件验证结果；若因环境或硬件不可用而未验证，应明确说明。
