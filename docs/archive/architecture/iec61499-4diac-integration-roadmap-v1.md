# 华颜与 IEC 61499 / eclipse 4diac 集成路线图 V1

## 1. 背景与定位

### 1.1 IEC 61499 是什么
IEC 61499 是面向分布式自动化系统的功能块标准，核心概念：
- **功能块（Function Block）**：封装功能与数据，具有输入/输出事件与变量。
- **设备（Device）**：运行功能块的物理或虚拟节点。
- **资源（Resource）**：设备内部的执行单元。
- **应用（Application）**：跨设备分布的功能块网络。
- **管理系统（Management Services）**：配置、部署与在线调试服务。

### 1.2 eclipse 4diac 是什么
eclipse 4diac 是 IEC 61499 的开源实现，包括：
- **FORTE**：轻量级运行时（适合嵌入式 / 边缘设备）。
- **4diac IDE**：基于 Eclipse 的工程设计与部署工具。
- **通信栈**：支持 OPC UA、Modbus、Mqtt 等工业协议。

### 1.3 华颜与 IEC 61499 / 4diac 的关系定位
华颜定位为**工业组态平台**（Designer + Runtime），而 IEC 61499 / 4diac 定位为**分布式控制执行环境**。
两者互补而非竞争：
- **华颜 Designer**：负责 HMI 页面组态、页面逻辑编排、绑定配置、资产管理。
- **华颜 Runtime**：负责 HMI 页面渲染、实时数据展示、报警展示、人机交互。
- **4diac FORTE**：负责底层分布式控制逻辑（PLC 级别的功能块执行、通信、实时性）。
- **4diac IDE**：负责功能块网络设计与部署配置（独立于华颜存在）。

关系类比：
```
4diac FORTE（控制执行层）←→ 华颜 Runtime（人机交互层）
4diac IDE（工程设计层）  ←→ 华颜 Designer（页面组态层）
```

**不是替代关系，是桥接关系。**

## 2. 为什么重要但不紧急

### 2.1 为什么重要
1. **分布式控制与 HMI 分离**：工业 4.0 趋势要求控制与展示解耦，IEC 61499 天然适合这一架构。
2. **边缘计算路线**：FORTE 可运行在边缘设备上，华颜 Runtime 可作为边缘侧 HMI。
3. **多设备协同**：4diac 的分布式功能块模型与华颜的多页面、多子系统模型有映射潜力。
4. **开放生态接入**：4diac 社区活跃，接入 4diac 意味着华颜可以接入更广泛的工业设备生态。
5. **真实工程结构收口**：未来华颜工程文件可能需要与 4diac 应用配置进行双向同步。

### 2.2 为什么当前不紧急
1. **当前主线清晰**：华颜当前 P0 是组态平台 MVP，控制逻辑还未进入核心路径。
2. **工程模型尚未固化**：当前 `ProjectDocument / PageModel / WidgetInstanceModel` 还在演进中，提前绑定 IEC 61499 可能限制灵活性。
3. **团队能力准备**：IEC 61499 / 4diac 需要专项学习成本，当前阶段投入产出比低。
4. **依赖独立演进**：4diac 本身也在快速演进，提前绑定可能产生技术债务。

## 3. 三阶段集成路线

### 第一阶段：架构预埋（当前阶段 ~ 未来 2-3 个 PR）

**目标**：不影响当前主线，在架构层面埋入集成落点。

**具体动作**：
- 在 `ProjectDocument` 中预留 `controlConfiguration` 字段槽位（JSON blob），用于未来存储与 4diac 应用配置的映射关系。
- 在 `ComponentMetadata` 中增加 `iec61499Type` 可选字段，标识组件对应的 IEC 61499 功能块类型。
- 在 `RuntimeProjectScene` 中预留 `controlRuntimeRef` 引用属性，未来的外部控制运行时可通过此引用接入。
- 在工程文档中记录本路线图，建立长期主线与当前短线的认知对齐。
- **本阶段不接入任何 4diac 运行时，只做数据结构的预留。**

**验收标准**：
- 工程文档落地。
- `ProjectDocument` 包含 `controlConfiguration` 占位字段。
- `ComponentMetadata` 包含 `iec61499Type` 可选字段。
- 主线 CMake / Build / Install / Designer / Runtime 验证继续通过。

### 第二阶段：数据映射层（中期，约 3-5 个 PR）

**目标**：建立华颜工程模型与 4diac 应用配置之间的语义映射。

**具体动作**：
- 实现 `Iec61499ProjectMapper`：将华颜 `ProjectDocument` 中的页面结构、组件实例、绑定关系映射为 4diac 应用配置文件（XML 或 FBZIP）。
- 实现 `Iec61499RuntimeBridge`：将 4diac FORTE 的运行时数据（事件、变量）桥接为华颜 Runtime 可消费的 tag 读写接口。
- 在 `TagService` 接口层增加 `controlRuntimeSource` 选项，支持切换本地模拟 tag 服务 / 4diac FORTE OPC UA 服务。
- 继续在 Designer 侧完善组件的 `iec61499Type` 元数据标注。
- 建立 4diac FORTE 的 Docker 部署模板（`tools/4diac/`）。

**验收标准**：
- 华颜工程可导出为 4diac 应用配置骨架（不含控制逻辑）。
- 华颜 Runtime 可通过 OPC UA 读取 4diac FORTE 的运行时数据（stub）。
- Designer 中组件的 `iec61499Type` 字段在 Inspector 中可见。
- 不破坏当前主线任何验证。

### 第三阶段：运行态集成（远期，>5 个 PR）

**目标**：实现华颜 Runtime 与 4diac FORTE 的真实运行态集成。

**具体动作**：
- 部署 4diac FORTE 到边缘目标设备（或 Docker 环境）。
- 华颜 Runtime 接入 4diac FORTE 的 OPC UA 服务器，建立真实数据通道。
- 实现双向数据同步：华颜的写入操作通过 4diac 的 Management Services 触发功能块行为。
- 在华颜 Designer 中增加 IEC 61499 功能块的页面组件拖放（基于 FORTE 支持的 FB 类型库）。
- 实现工程文件的双向同步：华颜页面变更 → 更新 4diac 应用配置；4diac 功能块网络变更 → 同步到华颜组件实例。
- 支持离线 / 在线模式切换：离线时使用本地模拟控制逻辑，在线时切换到 4diac FORTE。

**验收标准**：
- 华颜 Designer 可从 4diac FORTE 动态发现可用功能块类型。
- 华颜 Runtime 可实时展示 4diac FORTE 运行态数据。
- 华颜工程文件与 4diac 应用配置可双向同步。
- 支持边缘设备部署场景。

## 4. 关键映射点分析

### 4.1 ProjectDocument ↔ 4diac 应用配置

华颜 `ProjectDocument` 结构：
```
ProjectDocument
├── meta（名称、版本、描述）
├── pages[]
│   ├── id, title, templateType
│   └── items[]（WidgetInstance）
│       ├── id, nodeKind, position
│       ├── properties
│       ├── bindings
│       └── actions
├── tags[]
└── assets[]
```

4diac 应用配置结构：
```
Application
├── Device（目标设备）
├── Resource（执行资源）
├── FBNetwork（功能块网络）
│   ├── FunctionBlocks[]
│   │   ├── type（FB 类型名，如 ECC, EVENT_GENERATOR）
│   │   ├── inputs / outputs
│   │   └── events
│   └── Connections（事件与数据连接）
└── ManagementServices（部署配置）
```

**映射设计**：
| 华颜概念 | 4diac 概念 | 映射说明 |
|---------|-----------|---------|
| `Page` | `Resource` | 每个 Page 映射为一个 Resource |
| `WidgetInstance` | `FunctionBlock` | 每个组件实例映射为一个 FB 实例 |
| `ComponentMetadata.kind` | `FB type name` | 元数据的 kind 对应 FORTE 支持的 FB 类型 |
| `Binding` | `Data Connection` | 华颜绑定映射为 4diac 数据连接 |
| `Action` | `Event Connection` | 华颜动作映射为 4diac 事件连接 |
| `Tag` | `IEC 61499 Variable` | tag 映射为 FB 的输入/输出变量 |

### 4.2 ComponentMetadata ↔ IEC 61499 功能块类型

在 `ComponentMetadata` 中增加可选字段：
```json
{
  "kind": "Motor",
  "title": "Motor Widget",
  "iec61499Type": "DT_MotorControl",
  "iec61499Category": "actuator",
  "defaultProperties": {
    "speed": 0,
    "status": "stopped"
  },
  "iec61499Interface": {
    "events": ["START", "STOP", "RESET"],
    "variables": ["speed", "status", "fault"]
  }
}
```

### 4.3 Runtime ↔ 4diac FORTE 运行态

**数据集成方式**：
- 首选 **OPC UA**（华颜 TagService 已有 OPC UA 支持计划）。
- 备选 **MQTT**（适合边缘场景）。
- FORTE 提供标准 OPC UA 服务器，华颜 Runtime 通过 OPC UA 读写 FB 变量。

**Tag 映射**：
```
华颜 Tag（motor_status）→ OPC UA Node（ns=2;s=Application1.Resource1.MotorFB1.status）
```

## 5. 边界定义

### 5.1 当前阶段边界（不做）
- **不**接入 4diac FORTE 运行时。
- **不**实现 IEC 61499 功能块解析器。
- **不**在 Designer 中增加 IEC 61499 功能块拖放。
- **不**建立 OPC UA 通信通道。
- **不**修改当前的 `ProjectDocument` 读写链。

### 5.2 未来接入条件
触发第二阶段的条件：
1. `ProjectDocument` 结构已稳定（连续 2 个 PR 无结构性变更）。
2. Designer 的组件元数据体系已完整（覆盖所有 P0 组件）。
3. TagService 接口已支持远程数据源切换。

触发第三阶段的条件：
1. 4diac FORTE 在目标边缘平台完成验证。
2. OPC UA 通信栈已在华颜 Runtime 中落地。
3. 华颜工程文件双向同步需求明确。

## 6. 技术风险与应对

| 风险 | 概率 | 影响 | 应对 |
|------|------|------|------|
| 4diac FORTE 实时性不足 | 低 | 中 | 评估阶段提前测试，选择合适通信频率 |
| IEC 61499 功能块类型爆炸 | 中 | 中 | 在 ComponentMetadata 层做类型抽象，不直接暴露所有 FB |
| 双向同步复杂度过高 | 高 | 高 | 第二阶段先做单向（华颜→4diac），第三阶段再扩双向 |
| 4diac 社区活跃度下降 | 低 | 中 | 保持接口抽象，避免硬依赖 4diac 特定 API |
| 与华颜主线冲突 | 中 | 高 | 本路线严格按"不影响主线"原则执行，阶段性验收 |

## 7. 参考资源

- [IEC 61499 标准官方文档](https://www.iec.ch/basecamp/factory-future/)
- [eclipse 4diac 官网](https://www.eclipse.org/4diac/)
- [FORTE GitHub 仓库](https://github.com/eclipse/forte)
- [4diac IDE 文档](https://www.eclipse.org/4diac/en_help.php)
- IEC 61499 与 OPC UA 的互补关系：OPC UA 负责信息建模与传输，IEC 61499 负责功能块执行与分布式协同。

## 8. 本文档版本

- V1：初始路线图，架构预埋阶段（当前 PR-BH）
