# dlt-viewer 通用协议解析插件 — 需求规格书 v2.0

## 一、项目概述

### 1.1 背景
当前 SLPM 插件（v1）仅支持 VIUMR SLPM/MR01 一种协议，解析逻辑硬编码在 C++ 中。左右舱 payload 差异、其他 AppId 的协议均无法复用，每次新增协议都需要修改 C++ 代码。

### 1.2 目标
将协议定义从 C++ 代码中解耦，改为 JSON 配置文件驱动。通用解析引擎按 JSON 定义解码 payload，新增协议只需添加 JSON 文件，不改 C++ 代码。

### 1.3 类比
类似 Wireshark 的解码器（Dissector）机制 — 引擎通用，协议定义可扩展。

---

## 二、术语定义

| 术语 | 说明 |
|------|------|
| Protocol JSON | 协议定义文件，描述 payload 字段布局、枚举映射、显示规则 |
| Engine | 通用解析引擎（C++），读取 Protocol JSON 并解码 DLT payload |
| Protocol ID | AppId + ContextId 的组合，用于匹配 DLT 帧与协议定义 |
| extends | 协议继承，子协议可覆盖父协议的部分字段 |
| ref:// | 枚举引用，复用同一协议内其他字段的枚举定义 |

---

## 三、Protocol JSON 格式定义

### 3.1 完整 Schema

```json
{
  "protocol": {
    "name": "string (必填), 协议唯一标识",
    "description": "string (可选), 协议描述",
    "appId": "string (必填), DLT AppId, 4 ASCII 字符",
    "contextId": "string (必填), DLT ContextId, 4 ASCII 字符",
    "payloadLength": "number (必填), 期望的 payload 字节数",
    "validateLength": "boolean (可选, 默认 true), 是否校验 payload 长度",
    "extends": "string (可选), 父协议文件名（不含 .json 后缀）"
  },

  "fields": [
    {
      "offset": "number (必填), 字节偏移（从 0 开始）",
      "name": "string (必填), 字段英文名（用于模板变量引用）",
      "label": "string (可选), 字段中文标签（详情面板显示），默认取 name",
      "type": "string (必填), 字段类型: enum | enum_array | uint8 | uint16 | uint32 | hex | bitmask | string",
      "length": "number (仅 enum_array/bitmask/string 必填), 字段占用的字节数",
      "enums": "object | string (enum/enum_array 必填), 枚举映射表或 ref://引用",
      "endianness": "string (仅 uint16/uint32, 可选, 默认 big), big | little",
      "hidden": "boolean (可选, 默认 false), 是否在详情面板隐藏",
      "compareWith": {
        "field": "number, 对比字段的 offset",
        "arrows": {
          "wakeup":   { "from": ["number|array"], "to": ["number|array"] },
          "sleep":    { "from": ["number|array"], "to": ["number|array"] },
          "nochange": { "from": "\"*\"|number", "to": "\"=\"|number" }
        }
      },
      "color": "object (可选), { value: colorName }，* 表示默认",
      "highlight": "object (可选), { value: normal|warning|error }，* 表示默认",
      "networkLabels": "array[string] (仅 enum_array), 各字节的网络通道名称",
      "display": "string (仅 enum_array, 可选), grid | list, 默认 list"
    }
  ],

  "summary": {
    "template": "string, 列表摘要模板，{FieldName} 引用字段值",
    "shortTemplate": "string (可选), 简短摘要模板"
  }
}
```

### 3.2 字段类型详细说明

#### enum — 单字节枚举映射
```json
{
  "offset": 0, "name": "CanNmState", "label": "CAN NM 状态",
  "type": "enum",
  "enums": { "0": "NM_STATE_UNINIT", "1": "NM_STATE_BUS_SLEEP", "4": "NM_STATE_NORMAL_OPERATION" }
}
```
- 解码：payload[offset] → enums[value]，未知值显示 `Unknown(value)`
- 显示：`NM_STATE_NORMAL_OPERATION(4)`

#### enum_array — 连续多字节同类型枚举
```json
{
  "offset": 7, "name": "ComStates", "label": "Com 网络状态",
  "type": "enum_array", "length": 8,
  "enums": { "0": "Com_SleepMode", "1": "Com_WakeMode", "2": "Com_PreSleepMode", "3": "Com_WaitSleepMode" },
  "networkLabels": ["CAN(VIUBUS)", "ETH_SYN", "ETH_DCM", "LIN1", "LIN2", "LIN3", "ETH_DLT", "ETH_VLAN2"],
  "display": "grid"
}
```
- 解码：payload[offset] ~ payload[offset+length-1]，逐字节查 enums
- 显示：grid 模式下 2×4 网格，list 模式下逐行

#### uint8 / uint16 / uint32 — 无符号整数
```json
{ "offset": 2, "name": "TimerValue", "label": "休眠计时器", "type": "uint32" }
```
- uint8：1 字节，uint16：2 字节（endianness 可配），uint32：4 字节
- 显示：十进制数值

#### hex — HEX 原始显示
```json
{ "offset": 10, "name": "Reserved", "label": "保留字段", "type": "hex" }
```
- 显示：0xXX

#### bitmask — 位域解析
```json
{
  "offset": 3, "name": "StatusBits", "label": "状态位",
  "type": "bitmask", "length": 1,
  "enums": { "0": "Bit0_描述", "1": "Bit1_描述", "2": "Bit2_描述" }
}
```
- 解码：逐 bit 检查，bit N = 1 时显示 enums[N]
- 显示：所有置位 bit 的描述列表

#### string — ASCII 字符串
```json
{ "offset": 4, "name": "ModuleName", "label": "模块名", "type": "string", "length": 8 }
```
- 解码：逐字节转 ASCII，非可打印字符显示 `.`
- 显示：字符串

### 3.3 枚举引用 — ref://

同一协议内复用枚举定义：

```json
{ "offset": 1, "name": "LastCanNmState", "type": "enum", "enums": "ref://0" }
```
- `ref://N`：引用 offset=N 的字段的 enums 定义
- 解析时自动替换为被引用字段的 enums 内容

### 3.4 协议继承 — extends

```json
// slpm_ml01.json
{
  "protocol": {
    "name": "SLPM_ML01",
    "appId": "SLPM",
    "contextId": "ML01",
    "extends": "slpm_mr01"
  },
  "fields": [
    {
      "offset": 2, "name": "LocalWakeSrc", "label": "本地唤醒源（左舱）",
      "type": "enum",
      "enums": { "0": "Unknown", "1": "BUS", "2": "KL15", "3": "LeftRearSeat..." }
    }
  ]
}
```

继承规则：
1. 先加载父协议完整定义
2. 子协议的 `protocol` 字段按需覆盖（name/appId/contextId 必须覆盖）
3. 子协议的 `fields` 按 `offset` 覆盖父协议同 offset 字段
4. 子协议中未列出的字段自动继承父协议
5. `summary` 不继承，子协议需自行定义（或省略使用默认格式）
6. 支持多级继承（A extends B, B extends C）

---

## 四、通用解析引擎需求

### 4.1 协议加载

| 需求ID | 需求 | 优先级 | 说明 |
|--------|------|--------|------|
| E-001 | 扫描 protocols/ 目录加载所有 .json | P0 | 插件初始化时执行 |
| E-002 | 解析 extends 继承链 | P1 | 递归加载父协议，合并字段 |
| E-003 | 解析 ref:// 枚举引用 | P1 | 运行时替换为实际枚举表 |
| E-004 | JSON Schema 校验 | P2 | 加载时校验格式，校验失败跳过该文件并输出警告 |
| E-005 | 未知值容错 | P0 | 枚举值超出范围显示 `Unknown(value)`，不崩溃 |
| E-006 | payload 长度校验 | P0 | validateLength=true 时，长度不匹配标记为异常帧 |

### 4.2 帧匹配与解码

| 需求ID | 需求 | 优先级 | 说明 |
|--------|------|--------|------|
| E-010 | 按 AppId+ContextId 自动匹配协议 | P0 | 遍历已加载协议，匹配帧的 AppId/ContextId |
| E-011 | 多协议同时解析 | P0 | 同一 DLT 文件中不同帧可用不同协议解码 |
| E-012 | 未匹配帧透传 | P0 | 无匹配协议的 SLPM 帧，显示原始 HEX |
| E-013 | 逐字段解码 | P0 | 按 fields 定义解析 payload 每个字节 |
| E-014 | compareWith 语义标注 | P1 | 对比两个枚举字段，生成唤醒⚡/休眠🌙/无变化➖标注 |
| E-015 | 摘要模板渲染 | P1 | 按 summary.template 生成列表摘要列 |

### 4.3 显示渲染

| 需求ID | 需求 | 优先级 | 说明 |
|--------|------|--------|------|
| E-020 | 按 color 规则渲染 | P1 | 字段值匹配 color 定义时应用前景/背景色 |
| E-021 | 按 highlight 规则渲染 | P1 | normal/warning/error 三级高亮 |
| E-022 | enum_array grid 显示 | P2 | Com 网络状态等字段以网格形式展示 |
| E-023 | 状态变化方向颜色 | P1 | 唤醒→绿色，休眠→蓝色，无变化→灰色 |

---

## 五、UI 需求

### 5.1 协议选择

| 需求ID | 需求 | 优先级 | 说明 |
|--------|------|--------|------|
| U-001 | 协议下拉框 | P0 | 顶部下拉框切换当前查看的协议，默认 Auto |
| U-002 | Auto 模式 | P0 | 自动按 AppId+ContextId 匹配协议，所有协议的帧混合展示 |
| U-003 | 协议列表显示 | P1 | 下拉框中显示协议名+AppId+ContextId |

### 5.2 帧列表（复用 v1）

| 列 | 内容 | 说明 |
|----|------|------|
| 时间戳 | DLT 帧时间 | 复用 v1 |
| ECU ID | 来源 ECU | 复用 v1 |
| 协议 | 协议名 | **新增**，显示匹配的协议名 |
| 原始 Payload | HEX 显示 | 复用 v1 |
| 解码摘要 | 模板渲染 | 改为按 summary.template 生成 |

### 5.3 选中帧详情面板

- 逐字段展示：字段标签 + 枚举名(值)
- compareWith 字段：额外显示变化方向箭头
- enum_array 字段：按 display 配置展示（grid/list）
- hidden=true 的字段不在详情面板显示

### 5.4 颜色图例

列表上方或侧边显示颜色图例，说明各颜色含义。

---

## 六、文件结构

```
plugin/slpmplugin/
├── protocols/                  ← 协议定义文件目录
│   ├── slpm_mr01.json          ← 右舱休眠管理（已有协议的 JSON 化）
│   ├── slpm_ml01.json          ← 左舱休眠管理（extends mr01）
│   └── ...                     ← 未来扩展
├── slpmplugin.h/cpp            ← 插件主类（改造：加载协议、分发帧）
├── protocolengine.h/cpp        ← 通用解析引擎（新增：JSON 解析、字段解码、模板渲染）
├── protocolmodel.h/cpp         ← 协议数据模型（新增：JSON 结构映射）
├── slpmwidget.h/cpp            ← UI（改造：协议下拉框、通用详情面板）
└── CMakeLists.txt
```

---

## 七、验收标准

### v2.0 基础版验收

1. ✅ 将现有 SLPM/MR01 硬编码解析迁移为 `slpm_mr01.json`，功能不退化
2. ✅ 加载 `slpm_ml01.json`（extends mr01），左右舱 SLPM 帧均可正确解析
3. ✅ 协议下拉框可切换 Auto / 指定协议
4. ✅ 未知 AppId+ContextId 的帧不崩溃，显示原始 HEX
5. ✅ 枚举值超出范围显示 `Unknown(value)`，不崩溃
6. ✅ payload 长度不匹配时标记异常，不丢弃

### v2.1 增强版验收

1. ✅ compareWith 语义标注正常工作
2. ✅ color / highlight 规则正确渲染
3. ✅ summary 模板正确渲染
4. ✅ ref:// 枚举引用正确解析

---

## 八、开发约束

| 项目 | 约束 |
|------|------|
| 语言 | C++17 (Qt 6) |
| JSON 库 | Qt 自带 QJsonDocument（不引入第三方库） |
| 协议文件编码 | UTF-8 |
| 向后兼容 | v1 的 tag `v2.30.0-n80ks-slpm-1.0` 仍可编译运行 |
| sandbox 工作流 | 继续使用 sandbox 开发 → cherry-pick 合并主仓库 |
