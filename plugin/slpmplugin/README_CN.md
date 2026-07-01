# SLPM 插件 v2 — JSON 驱动协议解析引擎

**分支**: `internal/n80ks-slpm-plugin`  
**版本**: v2.0（2026-06-12）  
**语言**: C++17 (Qt5/Qt6)

## 目录

- [功能概述](#功能概述)
- [v2 架构](#v2-架构)
- [快速开始](#快速开始)
- [协议定义格式](#协议定义格式)
- [protocol_gen 工具](#protocol_gen-工具)
- [支持的协议](#支持的协议)
- [常见问题](#常见问题)

---

## 功能概述

SLPM 插件是 dlt-viewer 的扩展插件，用于解析 VIUMR/VIUL 域控制器的多种 DLT 日志协议。v2 版本将协议定义从硬编码 C++ 代码改为 **JSON 配置文件驱动**，支持：

- ✅ 无需修改 C++ 代码即可新增协议
- ✅ 通用解析引擎，支持 80+ 协议定义
- ✅ 灵活的字段类型（枚举、位域、数组、字符串等）
- ✅ 协议继承与字段引用（DRY 原则）
- ✅ 状态转变识别（唤醒/睡眠/无变化）
- ✅ 网格化显示多字节状态数组

---

## v2 架构

### 核心组件

```
┌──────────────────────────────────┐
│   DLT Message (AppId + CtxId)    │
└────────────┬─────────────────────┘
             │ payload (15-60 bytes)
             ▼
┌──────────────────────────────────┐
│   ProtocolEngine (通用解析器)     │
│  - 加载 protocols/*.json          │
│  - 按 FieldDef 解码 payload       │
│  - 递归处理 extends 继承          │
│  - 替换 ref:// 枚举引用           │
└────────────┬─────────────────────┘
             │
             ▼
┌──────────────────────────────────┐
│   DecodedFrame + FieldValue      │
│  - 字段值映射 + 显示规则          │
│  - 状态转变标记（颜色/图标）      │
└──────────────────────────────────┘
```

### 关键类

| 类 | 文件 | 职责 |
|-----|------|------|
| `ProtocolEngine` | `protocolengine.cpp/h` | 加载 JSON、解析字段、管理缓存 |
| `ProtocolModel` | `protocolmodel.h` | 数据结构定义（ProtocolDef、FieldDef、CompareArrow） |
| `SlpmWidget` | `slpmwidget.cpp/h` | UI 显示（表格、详情面板） |
| `SlpmPlugin` | `slpmplugin.cpp/h` | 插件入口、消息处理 Hook |

---

## 快速开始

### 编译与安装

#### Windows (Qt 6.11.1 + MinGW)

```bash
# 在主仓库根目录
cd dlt-viewer
mkdir build && cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=E:\Qt\6.11.1\mingw_64\lib\cmake ..
cmake --build . --target slpmplugin

# 或编译全部
cmake --build .
```

#### Linux / macOS

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --target slpmplugin
```

### 部署协议文件

编译后的插件在 `build/bin/plugins/libslpmplugin.dll`（Windows）或 `.so`（Linux）。  
协议定义需要手动部署到插件目录：

```bash
# Windows
mkdir build\bin\plugins\protocols
copy plugin\slpmplugin\protocols\*.json build\bin\plugins\protocols\

# Linux / macOS
mkdir -p build/bin/plugins/protocols
cp plugin/slpmplugin/protocols/*.json build/bin/plugins/protocols/
```

或使用 CMake install：
```bash
cmake --install . --prefix install
```

### 运行

在 dlt-viewer 中打开一个包含 SLPM 消息的 `.dlt` 文件，插件会自动解析：

```bash
./build/bin/dlt-viewer path/to/example.dlt
```

---

## 协议定义格式

### 完整 Schema

每个协议定义为一个 JSON 文件，存放在 `plugin/slpmplugin/protocols/` 目录。

```json
{
  "protocol": {
    "name": "viul_slpm_ml01",
    "description": "VIUL Sleep Manager (Left) - MR01 Protocol",
    "appId": "SLPM",
    "contextId": "ML01",
    "payloadLength": 15,
    "validateLength": true,
    "extends": null
  },
  
  "fields": [
    {
      "offset": 0,
      "name": "SleepState",
      "label": "睡眠状态",
      "type": "enum",
      "enums": {
        "0": "SLEEP_STATE_UNINIT",
        "1": "SLEEP_STATE_AWAKE",
        "2": "SLEEP_STATE_SLEEP_PENDING",
        "3": "SLEEP_STATE_SLEEPING"
      }
    },
    {
      "offset": 1,
      "name": "ComStates",
      "label": "通讯网络状态",
      "type": "enum_array",
      "length": 8,
      "enums": {
        "0": "Com_SleepMode",
        "1": "Com_WakeMode",
        "2": "Com_PreSleepMode"
      },
      "networkLabels": ["CAN", "ETH_SYN", "ETH_DCM", "LIN1", "LIN2", "LIN3", "ETH_DLT", "ETH_VLAN2"],
      "display": "grid",
      "compareWith": {
        "field": 10,
        "arrows": {
          "wakeup": { "from": [0], "to": [1] },
          "sleep": { "from": [1], "to": [0] },
          "nochange": { "from": "*", "to": "=" }
        }
      }
    }
  ],
  
  "summary": {
    "template": "Sleep: {SleepState} | Networks: {ComStates}",
    "shortTemplate": "{SleepState}"
  }
}
```

### 字段类型详解

#### 1. `enum` — 单字节枚举

```json
{
  "offset": 0,
  "name": "State",
  "type": "enum",
  "enums": { "0": "INIT", "1": "ACTIVE", "2": "ERROR" }
}
```

显示示例：`ACTIVE(1)`

#### 2. `enum_array` — 多字节枚举数组（通常用于网络通道状态）

```json
{
  "offset": 1,
  "name": "NetStates",
  "type": "enum_array",
  "length": 8,
  "enums": { "0": "Sleep", "1": "Wake" },
  "networkLabels": ["CAN", "ETH", "LIN1", "LIN2", ...],
  "display": "grid"  // 或 "list"
}
```

在表格中显示为 2×4 网格（grid）或逐行列表（list）。

#### 3. `uint8`, `uint16`, `uint32` — 无符号整数

```json
{
  "offset": 9,
  "name": "ErrorCode",
  "type": "uint32",
  "endianness": "big"  // 默认为 big (网络字节序)
}
```

#### 4. `hex` — 十六进制字节序列

```json
{
  "offset": 5,
  "name": "RawData",
  "type": "hex",
  "length": 2
}
```

显示示例：`0xAB 0xCD`  
**注意**：当前实现每次读 1 字节，多字节数据建议用 `uint16/uint32`。

#### 5. `bitmask` — 位域

```json
{
  "offset": 3,
  "name": "Flags",
  "type": "bitmask",
  "length": 1,
  "enums": {
    "0": "Bit0_Flag",
    "1": "Bit1_Flag",
    "2": "Bit2_Flag"
  }
}
```

#### 6. `string` — 字符串

```json
{
  "offset": 10,
  "name": "DeviceName",
  "type": "string",
  "length": 5
}
```

### 高级特性

#### 协议继承 (`extends`)

子协议可继承父协议，覆盖特定字段：

```json
{
  "protocol": {
    "name": "viul_slpm_ml02",
    "extends": "viul_slpm_ml01",
    "payloadLength": 16
  },
  "fields": [
    { "offset": 15, "name": "Extra", "type": "uint8" }
  ]
}
```

#### 枚举引用 (`ref://`)

复用同一协议内其他字段的枚举定义：

```json
{
  "fields": [
    {
      "offset": 0,
      "name": "PrimaryState",
      "type": "enum",
      "enums": { "0": "SLEEP", "1": "WAKE" }
    },
    {
      "offset": 1,
      "name": "SecondaryState",
      "type": "enum",
      "enums": "ref://0"  // 引用 offset 0 字段的枚举
    }
  ]
}
```

#### 状态转变识别 (`compareWith`)

识别字段相对前值的变化（唤醒、睡眠、无变化）：

```json
{
  "offset": 1,
  "name": "State",
  "type": "enum",
  "compareWith": {
    "field": 10,  // 参考字段的 offset（通常是时间戳）
    "arrows": {
      "wakeup": { "from": [0], "to": [1] },       // 从睡眠到唤醒
      "sleep": { "from": [1], "to": [0] },        // 从唤醒到睡眠
      "nochange": { "from": "*", "to": "=" }      // 无变化（值相同）
    }
  }
}
```

UI 效果：不同的箭头颜色 + 图标指示转变方向。

---

## protocol_gen 工具

### 概述

`protocol_gen` 是一个 Python 工具，从 C 源码头文件中提取 `typedef enum` 定义，按配置生成 Protocol JSON。

**位置**：`E:\workspace\DBG_TOOLS\tools\protocol_gen\`

### 安装与配置

#### 目录结构

```
protocol_gen/
├── gen.py              # 主程序（正则解析 C 头文件）
├── config.yaml         # 协议定义与源文件映射
├── templates/          # JSON 模板文件（template.json）
└── generated/          # 输出目录
```

#### config.yaml 配置

```yaml
sources:
  VIUR: E:\workspace\DBG_TOOLS\VIUMR_SW\VIUR\00_Source\BSW
  VIUL: E:\workspace\DBG_TOOLS\VIUMR_SW\VIUL\00_Source\BSW

protocols:
  - name: slpm_mr01
    template: slpm.template.json
    appId: SLPM
    contextId: MR01
    enum_vars:      # C 头文件中的 typedef enum
      - SleepState
      - ComMode
    networkLabels:  # 用于 enum_array 的标签
      - CAN_VIUBUS
      - ETH_SYN
      - ETH_DCM
```

### 使用方法

#### 环境准备

此环境下 Python 可能指向 Python 2.x（导致语法错误）。必须显式使用 Python 3：

```powershell
# 设置控制台编码为 UTF-8（避免打印▶时 UnicodeEncodeError）
$env:PYTHONIOENCODING = 'utf-8'

# 运行单个协议生成
py -3 gen.py slpm_mr01 --deploy

# 生成多个协议
py -3 gen.py slpm_mr01 slpm_ml01 ioc0_hsd1 --deploy

# 仅生成（不部署到 build/）
py -3 gen.py slpm_mr01
```

#### --deploy 参数

- 生成 JSON 到 `plugin/slpmplugin/protocols/`
- 同时复制到 `build/bin/plugins/protocols/`（如果 build 目录存在）
- 可立即在运行中的 dlt-viewer 看到效果（需要 Watch 机制）

### 输出示例

生成的 JSON 文件名形式：`{source}_{protocol_name}.json`

例如：`viur_slpm_mr01.json`、`viul_ioc0_hsd1.json`

---

## 支持的协议

### VIUL (Left) 协议

| Protocol | AppId | CtxId | Payload | 说明 |
|----------|-------|-------|---------|------|
| SLPM_ML01 | SLPM | ML01 | 15 B | Sleep Manager |
| DTCM_ML01 | DTCM | ML01 | 变长 | DTC Manager |
| IOC0_HSD1-3 | IOC0 | HSD1-3 | 60 B | Core 0 执行器反馈 |
| IOC1_HSD1-5, LSD1-2 | IOC1 | HSD*, LSD* | 11-15 B | Core 1 执行器反馈 |
| OS_RNT1-3, TRAP | OS | RNT*, TRAP | 变长 | 操作系统消息 |
| PWRM_ML01 | PWRM | ML01 | 8 B | 电源管理 |
| 其他 (COMI, ISRI, PEPS, ROUT, RSET 等) | 多种 | 多种 | 多种 | 功能模块协议 |

### VIUR (Right) 协议

| Protocol | AppId | CtxId | Payload | 说明 |
|----------|-------|-------|---------|------|
| SLPM_MR01 | SLPM | MR01 | 15 B | Sleep Manager |
| DTCM_MR01 | DTCM | MR01 | 变长 | DTC Manager |
| IOC0_HSD1-2 | IOC0 | HSD1-2 | 60 B | Core 0 执行器反馈 |
| IOC1_HBD1-5, HSD1-3, LSD1-2 | IOC1 | HBD*, HSD*, LSD* | 11-15 B | Core 1 执行器反馈 |
| OS_RNT1-3, CPUL, TRAP | OS | RNT*, CPUL, TRAP | 变长 | 操作系统消息 |
| PWRM_MR01 | PWRM | MR01 | 8 B | 电源管理 |
| 其他 (COMI, ISRI, PLGM, PSDR, RSET 等) | 多种 | 多种 | 多种 | 功能模块协议 |

**总计**：80+ 协议定义覆盖 VIUL/VIUR 两侧主要 ECU 模块。

---

## 常见问题

### Q: 新增一个协议需要修改代码吗？

**A**: 不需要。仅需新增 `protocols/your_protocol.json`，然后在 dlt-viewer 中重新加载插件即可。无需重新编译。

### Q: payload 长度校验失败会怎样？

**A**: 如果 JSON 中 `validateLength: true` 但实际 payload 长度不匹配，该消息将被跳过，日志中输出警告。设 `validateLength: false` 跳过校验。

### Q: 如何添加自定义颜色或高亮？

**A**: 在字段定义中加 `color` 和 `highlight`：

```json
{
  "offset": 0,
  "name": "ErrorCode",
  "type": "uint8",
  "color": { "0": "green", "1": "yellow", "2": "red", "*": "gray" },
  "highlight": { "2": "error", "*": "normal" }
}
```

### Q: protocol_gen 报错 "UnicodeEncodeError: 'gbk' codec can't encode character '▶'"？

**A**: 控制台编码问题。使用 `$env:PYTHONIOENCODING = 'utf-8'` 再运行：

```powershell
$env:PYTHONIOENCODING = 'utf-8'
py -3 gen.py your_protocol --deploy
```

### Q: 如何在表格中隐藏某个字段？

**A**: 在字段定义中设 `"hidden": true`：

```json
{
  "offset": 5,
  "name": "Reserved",
  "type": "hex",
  "length": 2,
  "hidden": true
}
```

该字段仍会被解析，但不显示在 UI。

### Q: 支持嵌套的结构体字段吗？

**A**: 暂不支持。当前每个字段是扁平的（单个 offset + length）。复杂结构建议拆为多个相邻字段。

---

## 开发工作流

### 本地开发环境

**主仓库** (`E:\workspace\DBG_TOOLS\dlt_viewer\dlt-viewer`)
- 分支：`internal/n80ks-slpm-plugin`
- 用于提交、push 到 GitHub fork

**Sandbox 工作区** (`E:\workspace\DBG_TOOLS\sandbox`)
- 分支：`internal/n80ks-slpm-plugin-dev`
- 用于迭代开发、快速编译测试
- 已预配置 Qt 6.11.1 + MinGW 环境

### 修改流程

1. **在 sandbox 开发**：
   ```bash
   cd E:\workspace\DBG_TOOLS\sandbox
   git checkout internal/n80ks-slpm-plugin-dev
   # 编辑 plugin/slpmplugin/ 或 protocols/
   cmake --build . --target slpmplugin
   ./build/bin/dlt-viewer path/to/test.dlt
   ```

2. **测试通过后同步到主仓库**：
   ```bash
   # 在主仓库
   cd E:\workspace\DBG_TOOLS\dlt_viewer\dlt-viewer
   # 手动复制文件或用 git fetch + cherry-pick
   git add plugin/slpmplugin/ ...
   git commit -m "..."
   git push fork internal/n80ks-slpm-plugin
   ```

3. **提交 PR 到 COVESA 官方仓库**（可选）

---

## 参考资源

- **Protocol JSON 规范**：[dlt-plugin-v2-requirements.md](../dlt-plugin-v2-requirements.md)
- **主仓库**：[github.com/COVESA/dlt-viewer](https://github.com/COVESA/dlt-viewer)
- **Your Fork**：[github.com/zhangd732/dlt-viewer](https://github.com/zhangd732/dlt-viewer)

---

## 许可证

Mozilla Public License 2.0 (MPL-2.0)

同主仓库保持一致。
