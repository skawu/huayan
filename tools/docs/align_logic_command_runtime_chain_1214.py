#!/usr/bin/env python3
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ZH = ROOT / "docs/zh-CN"
DATE = "2026-08-03"
TRACE_IDS = ("#1209", "#1214")

DOC_META = {
    "02-产品定义/业务架构总览.md": ("1.2", "产品负责人", "对齐业务逻辑聚合、发布基线与 RuntimePackage 的产品事实关系"),
    "03-需求规格/系统需求.md": ("1.2", "需求负责人", "对齐工业应用行为聚合、Action/Command 与生产运行包系统要求"),
    "03-需求规格/软件需求.md": ("1.2", "需求负责人", "对齐业务逻辑、Command 生命周期和 RuntimePackage 软件要求"),
    "04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md": ("1.1", "架构负责人", "明确业务逻辑在工业应用模型中的归属及 Action/Command/RuntimePackage 边界"),
    "04-系统架构/逻辑视图.md": ("1.2", "架构负责人", "统一业务逻辑、Command 与发布运行逻辑链"),
    "04-系统架构/数据视图.md": ("1.2", "架构负责人", "统一工业应用行为聚合及发布运行事实所有权"),
    "04-系统架构/模型驱动核心架构.md": ("1.4", "架构负责人", "统一业务逻辑聚合、Action/Command 与 RuntimePackage 核心边界"),
    "04-系统架构/Designer架构.md": ("1.2", "架构负责人", "明确 Designer 业务逻辑聚合与发布准备边界"),
    "04-系统架构/Runtime架构.md": ("1.2", "架构负责人", "明确生产 RuntimePackage 装载及 Action/Command 执行链"),
    "05-软件设计/Designer核心详细设计.md": ("1.2", "软件设计负责人", "明确业务逻辑聚合与 RuntimePackage 发布协作"),
    "05-软件设计/业务逻辑引擎详细设计.md": ("1.1", "软件设计负责人", "对齐工业应用行为聚合、Command 与发布运行投影"),
    "05-软件设计/Runtime核心详细设计.md": ("1.1", "软件设计负责人", "对齐 RuntimePackage 装载和 Action/Command/Adapter 执行链"),
    "06-体验设计/Designer交互设计入口.md": ("1.3", "体验设计负责人", "对齐业务逻辑编辑与 Action/Command 交互表达"),
    "06-体验设计/Runtime交互设计入口.md": ("1.2", "体验设计负责人", "对齐 RuntimePackage 装载与 Action/Command 结果交互"),
    "12-用户文档/Designer用户指南.md": ("1.1", "用户文档负责人", "对齐发布基线、RuntimeSnapshot 与 RuntimePackage 使用说明"),
    "12-用户文档/Runtime操作指南.md": ("1.1", "用户文档负责人", "统一 RuntimePackage 装载和受控 Command 操作说明"),
}


def replace_once(text: str, old: str, new: str, *, label: str) -> str:
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"{label}: expected one occurrence, got {count}")
    return text.replace(old, new, 1)


def replace_meta(text: str, key: str, value: str) -> str:
    updated, count = re.subn(rf"(?m)^{re.escape(key)}:.*$", f"{key}: {value}", text, count=1)
    if count != 1:
        raise RuntimeError(f"metadata key {key!r} missing or duplicated")
    return updated


def add_trace_links(text: str) -> str:
    inline = re.search(r"(?m)^trace_links:\s*\[(.*?)\]\s*$", text)
    if inline:
        values = inline.group(1).strip()
        for trace in TRACE_IDS:
            quoted = f'"{trace}"'
            if quoted not in values:
                values = f"{values}, {quoted}" if values else quoted
        return text[: inline.start()] + f"trace_links: [{values}]" + text[inline.end() :]

    block = re.search(r"(?m)^trace_links:\s*$", text)
    if not block:
        raise RuntimeError("trace_links metadata missing")
    insertion = "".join(f'\n  - "{trace}"' for trace in TRACE_IDS if f'"{trace}"' not in text)
    return text[: block.end()] + insertion + text[block.end() :]


def append_revision(text: str, revision: str, owner: str, summary: str) -> str:
    marker = "## 修订记录"
    start = text.find(marker)
    if start < 0:
        raise RuntimeError("revision section missing")
    separator = text.find("|---|---|---|---|---|", start)
    if separator < 0:
        raise RuntimeError("revision table separator missing")
    line_end = text.find("\n", separator)
    row = f"| {revision} | {DATE} | {summary} | {owner} | 项目负责人 |\n"
    return text[: line_end + 1] + row + text[line_end + 1 :]


def prepare(path: Path, revision: str, owner: str, summary: str) -> str:
    text = path.read_text(encoding="utf-8")
    current = re.search(r'(?m)^document_revision:\s*"?([^"\n]+)"?\s*$', text)
    if not current:
        raise RuntimeError(f"{path}: document_revision missing")
    if current.group(1).strip() == revision:
        raise RuntimeError(f"{path}: target revision already present")
    text = replace_meta(text, "document_revision", f'"{revision}"')
    text = replace_meta(text, "approved_on", DATE)
    text = replace_meta(text, "effective_on", DATE)
    text = replace_meta(text, "last_reviewed", DATE)
    text = add_trace_links(text)
    text = append_revision(text, revision, owner, summary)
    return text


def save(rel: str, text: str) -> None:
    (ZH / rel).write_text(text.rstrip() + "\n", encoding="utf-8")


def align_business_architecture() -> None:
    rel = "02-产品定义/业务架构总览.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    insertion = """## 与工业应用模型的关系

本文所称“业务逻辑定义”是面向产品和工程活动的聚合称谓，用于组织工业应用模型中的 Trigger、Condition、Rule、Action、Action Plan，以及必要的对象角色、工程绑定和监测引用。它不是第三个核心语义域，也不建立与 Industrial Application Definition / Industrial Application Instance 并列的工程事实源。

- 可复用业务结构、参数入口和默认编排属于 Industrial Application Definition，或由版本化业务逻辑模板/资产承载；
- 具体对象分配、成员绑定和工程特定配置属于 Industrial Application Instance；
- 业务逻辑运行实例和执行轨迹属于运行事实，不回写工业应用定义或工程实例；
- “发布与交付包”是业务层概括，规范实现必须落到 Release Baseline、RuntimeSnapshot、RuntimePackage 及其部署证据，不得形成独立发布事实源。

"""
    text = replace_once(text, "## 核心业务对象\n", insertion + "## 核心业务对象\n", label=rel)
    text = replace_once(
        text,
        "| 业务逻辑定义 | 描述一次系统级业务的触发、条件、步骤、人工参与和结果要求。 | 属于工程语义；具体结构由机器契约和软件设计定义。 |",
        "| 业务逻辑定义 | 面向产品和工程活动聚合工业应用行为编排，包括 Trigger、Condition、Rule、Action、Action Plan 及必要对象角色和绑定。 | 可复用结构属于 Industrial Application Definition 或版本化模板/资产；工程特定配置属于 Industrial Application Instance，不建立第三套模型。 |",
        label=rel,
    )
    text = replace_once(
        text,
        "| 发布与交付包 | 与版本、工程、配置边界和证据绑定的交付结果。 | 制品结构由发布与部署事实源定义。 |",
        "| 发布与交付包 | 与版本、工程、配置边界和证据绑定的业务交付结果。 | 由 Release Baseline、RuntimeSnapshot、RuntimePackage 和部署证据共同实现；本术语不拥有独立模型语义。 |",
        label=rel,
    )
    text = replace_once(
        text,
        "5. 发布与交付包固化通过批准的工程、业务逻辑、配置边界和证据。\n6. 运行实例装载交付结果，业务逻辑执行形成业务执行记录、诊断与反馈。",
        "5. 发布链从通过批准的工程形成 Release Baseline，再派生 RuntimeSnapshot 和 RuntimePackage，锁定业务逻辑聚合、配置边界和证据。\n6. 运行实例只装载已接纳 RuntimePackage；业务逻辑执行形成业务执行记录、诊断与反馈。",
        label=rel,
    )
    save(rel, text)


def align_system_requirements() -> None:
    rel = "03-需求规格/系统需求.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    replacements = {
        "| HY-SYS-002 | target | 系统必须以统一工程语义组织模型、页面、数据、绑定、动作、业务逻辑、告警、趋势、发布信息及其追踪关系。 |":
        "| HY-SYS-002 | target | 系统必须以统一工程语义组织模型、页面、数据、绑定、Action、工业应用行为编排、告警、趋势、发布信息及其追踪关系；“业务逻辑定义”不得形成与工业应用定义/实例并列的事实源。 |",
        "| HY-SYS-005 | target | Runtime 必须在无云服务和外部 AI 时装载并执行已发布工程，并对装载、运行和异常状态提供可诊断结果。 |":
        "| HY-SYS-005 | target | Runtime 必须在无云服务和外部 AI 时装载已接纳 RuntimePackage，执行其中由 Release Baseline 派生的 RuntimeSnapshot，并对装载、运行和异常状态提供可诊断结果。 |",
        "| HY-SYS-016 | target | 系统必须分离业务逻辑工程定义、业务逻辑发布版本、业务逻辑运行实例和业务逻辑执行轨迹；运行事实不得直接改写工程事实。 |":
        "| HY-SYS-016 | target | 系统必须分离工业应用实例中的业务逻辑聚合、其 RuntimeSnapshot/RuntimePackage 投影、业务逻辑运行实例和执行轨迹；运行事实不得直接改写工程事实，发布投影不得成为第二工程事实源。 |",
        "| HY-SYS-017 | target | 系统必须使获授权用户能够理解业务逻辑的当前步骤、等待条件、阻止原因、失败原因和最终结果；任何设备动作仍须经过受控 Action/Adapter 和外部控制器最终许可。 |":
        "| HY-SYS-017 | target | 系统必须使获授权用户能够理解业务逻辑的当前步骤、等待条件、阻止原因、失败原因和最终结果；设备 Command 必须经过 Action → Command Request/Execution → Adapter → 外部控制器最终许可，受控属性写入必须使用独立写入生命周期。 |",
    }
    for old, new in replacements.items():
        text = replace_once(text, old, new, label=rel)
    boundary = """- “业务逻辑定义”是工业应用行为编排的产品/工程聚合称谓，其正式语义由 Trigger、Condition、Rule、Action、Action Plan 及必要对象角色和绑定构成；不新增第三核心模型。
- 生产 Runtime 只消费已接纳 RuntimePackage；ProjectDocument 和工程修订是发布来源，不是生产 Runtime 的直接可变装载输入。
- Invoke Command 类型 Action 必须形成 Command Request 并跟踪 Command Execution/Result；Adapter 不把通用 Action 直接解释为对象命令。
"""
    text = replace_once(text, "## 外部系统责任边界\n", "## 统一模型与运行链约束\n\n" + boundary + "\n## 外部系统责任边界\n", label=rel)
    save(rel, text)


def align_software_requirements() -> None:
    rel = "03-需求规格/软件需求.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    replacements = {
        "| HY-SW-003 | target | 软件必须保持模型、页面、数据、绑定、动作、业务逻辑、告警、趋势和发布引用的一致性，并对悬空、冲突和不兼容引用给出可定位错误。 |":
        "| HY-SW-003 | target | 软件必须保持模型、页面、数据、绑定、Action、工业应用行为编排、告警、趋势和发布引用的一致性，并对悬空、冲突和不兼容引用给出可定位错误；业务逻辑聚合不得形成独立工程模型。 |",
        "| HY-SW-007 | target | Runtime 必须验证待装载工程及其依赖，在无云和外部 AI 时执行已发布工程，并报告装载、运行、资源和故障状态。 |":
        "| HY-SW-007 | target | Runtime 必须验证并只读装载已接纳 RuntimePackage，在无云和外部 AI 时执行其 RuntimeSnapshot，并报告装载、运行、资源和故障状态；不得直接装载可变 ProjectDocument。 |",
        "| HY-SW-013 | target | Designer 必须在现有业务逻辑工作区中支持创建、编辑、引用、校验和保存业务逻辑定义，并把编辑操作纳入工程命令、修订和撤销重做边界。 |":
        "| HY-SW-013 | target | Designer 必须在现有业务逻辑工作区中支持创建、编辑、引用、校验和保存工业应用行为编排的业务逻辑聚合，并把编辑操作纳入 Industrial Application Instance、工程命令、修订和撤销重做边界。 |",
        "| HY-SW-015 | target | Runtime 必须只读装载已批准且版本绑定的业务逻辑发布输入，创建具有唯一身份和生命周期的业务逻辑运行实例，并保持工程定义、发布版本、运行实例和执行轨迹分离。 |":
        "| HY-SW-015 | target | Runtime 必须从已接纳 RuntimePackage 的 RuntimeSnapshot 中只读装载业务逻辑运行投影，创建具有唯一身份和生命周期的运行实例，并保持工程应用实例、Release Baseline、RuntimeSnapshot/RuntimePackage、运行实例和执行轨迹分离。 |",
        "| HY-SW-017 | target | 业务逻辑中的设备写入和敏感服务调用必须复用完整 ActionRequest/Adapter 管道，实施身份、最小权限、输入校验、幂等或防重放、外部控制约束、明确结果和审计；结果未知时不得自动重复敏感动作。 |":
        "| HY-SW-017 | target | 业务逻辑中的设备 Command 必须经 Action Request/Execution 形成 Command Request，跟踪 Command Execution/Result 后再形成 Action Result；受控属性写入使用独立写入生命周期，二者通过 Adapter 进入外部控制边界并实施身份、权限、幂等、防重放、明确结果和审计。 |",
    }
    for old, new in replacements.items():
        text = replace_once(text, old, new, label=rel)
    text = replace_once(
        text,
        "- 业务逻辑定义必须处于 ProjectDocument 工程语义闭包中，但其内嵌、引用或子 Schema 组织由后续机器契约任务决定。",
        "- “业务逻辑定义”是 Industrial Application Definition / Instance 中行为编排的产品与软件聚合称谓；可复用结构归定义或模板/资产，工程对象分配、绑定和配置归实例。其持久化组织由机器契约决定，但不得建立并列工程根。",
        label=rel,
    )
    text = replace_once(
        text,
        "- Runtime 前端只提交业务请求并消费运行投影，不解释生产业务规则或直接调用 Adapter。",
        "- Runtime 前端只提交 Action Request 并消费运行投影，不解释生产业务规则、直接形成 Command 或调用 Adapter。",
        label=rel,
    )
    save(rel, text)


def align_adr() -> None:
    rel = "04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    old = "业务逻辑默认以工程中的工业对象、对象行为、状态、事件、能力要求和已批准平台能力表达业务语义；Tag、协议地址和原始变量只用于 Binding、适配配置和受控高级诊断，不得成为跨项目业务逻辑和模板复用的主要依据。"
    new = old + "\n\n本文所称“业务逻辑定义”不是新的模型类型，而是工业应用模型中 Trigger、Condition、Rule、Action、Action Plan 及必要对象角色、工程绑定和监测引用的聚合称谓。可复用结构属于 Industrial Application Definition 或版本化模板/资产；工程对象分配、绑定和工程特定配置属于 Industrial Application Instance。"
    text = replace_once(text, old, new, label=rel)
    text = replace_once(
        text,
        "- 装载已批准的业务逻辑发布输入；",
        "- 从已接纳 RuntimePackage 的 RuntimeSnapshot 中装载业务逻辑运行投影；",
        label=rel,
    )
    text = replace_once(
        text,
        "| ProjectDocument | 承载业务逻辑工程定义及其引用关系；具体字段由机器契约决定。 |",
        "| ProjectDocument | 承载 Industrial Application Instance 及其中业务逻辑聚合的工程投影和引用关系；不建立独立业务逻辑工程根，具体字段由机器契约决定。 |",
        label=rel,
    )
    text = replace_once(
        text,
        "| Action | 提供受控对象命令和服务调用，返回明确执行结果。 |",
        "| Action | 发起和协调业务影响；Invoke Command Action 形成 Command Request 并跟踪 Command Execution/Result，Controlled Property Write 使用独立写入生命周期。 |",
        label=rel,
    )
    text = replace_once(
        text,
        "- 业务逻辑定义进入统一工程事实链，但本 ADR 不决定 ProjectDocument 字段、Schema 组织或持久化结构。",
        "- 业务逻辑聚合进入 Industrial Application Definition / Instance 与统一工程事实链；其 Runtime 表示只作为 RuntimeSnapshot/RuntimePackage 投影，本 ADR 不决定字段、Schema 组织或持久化结构。",
        label=rel,
    )
    action_boundary = """## Action、Command 与 Adapter 边界

业务逻辑节点首先提交 Action Request。Invoke Command 类型 Action 必须形成对象 Command Request，并跟踪 Command Execution 和 Command Result 后，按 Action 自身完成条件形成 Action Result；受控属性写入必须使用 Requested、Rejected、Accepted、Applied、Failed、OutcomeUnknown 等独立写入语义。

Adapter 只负责把已经解析的 Command 或受控写入映射到外部控制系统，保留时间、质量、来源和错误；不得把通用 Action 直接解释为设备命令。Action Accepted、Command Accepted、外部接收、写入 Applied、Command Succeeded 和 Action Succeeded 是不同事实。

## 发布与运行投影边界

生产 Runtime 只消费已接纳 RuntimePackage。业务逻辑运行计划是从 Industrial Application Instance 经 Release Baseline 派生到 RuntimeSnapshot，并封装进 RuntimePackage 的只读投影；不得形成独立业务逻辑发布包或旁路工程事实源。ProjectDocument 和工程修订只作为发布来源与追踪依据，不是生产 Runtime 的直接可变装载输入。

"""
    text = replace_once(text, "## 外部控制与安全边界\n", action_boundary + "## 外部控制与安全边界\n", label=rel)
    save(rel, text)


def align_logical_view() -> None:
    rel = "04-系统架构/逻辑视图.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "业务逻辑引擎是跨越设计、发布和运行阶段的能力名称，不形成跨层反向依赖，也不预先要求独立部署单元。模型语义由《Huayan 模型体系设计》和 ADR-HY-009 负责，业务逻辑引擎只消费其受控投影。",
        "业务逻辑引擎是跨越设计、发布和运行阶段的能力名称，不形成跨层反向依赖，也不预先要求独立部署单元。“业务逻辑定义”是 Industrial Application Definition / Instance 中行为编排的聚合称谓，不是独立模型。模型语义由《Huayan 模型体系设计》和 ADR-HY-009 负责，业务逻辑引擎只消费其受控投影。",
        label=rel,
    )
    old_diagram = """Huayan 模型体系设计
  → ProjectDocument 工程语义
  → Designer 业务逻辑工作区
  → Application Service / 工程命令
  → 业务逻辑定义
  → 校验与 Mock 仿真
  → package / release 发布输入
  → Runtime 装载
  → runtime.engine 业务逻辑运行实例
      ├─ Event / Rule：触发与条件
      ├─ Binding：对象运行数据和质量
      ├─ Action：受控命令和服务调用
      ├─ Monitor：状态与诊断投影
      └─ Adapter：外部控制与业务系统边界
  → History / Audit：长期证据"""
    new_diagram = """Huayan 模型体系设计
  → Industrial Application Definition / Instance
      └─ 业务逻辑聚合：Trigger / Condition / Rule / Action / Action Plan
  → ProjectDocument 工程投影与工程命令
  → Designer 业务逻辑工作区
  → 校验与 Mock 仿真
  → Release Baseline
  → RuntimeSnapshot
  → RuntimePackage
  → Deployment / Load / Admission / Activation
  → runtime.engine 业务逻辑运行实例
      ├─ Event / Rule：触发与条件
      ├─ Binding：对象运行数据和质量
      ├─ Action：发起和协调业务影响
      │    ├─ Invoke Command → Command Request / Execution / Result
      │    └─ Controlled Property Write → 独立写入生命周期
      ├─ Monitor：状态与诊断投影
      └─ Adapter：映射 Command / 受控写入到外部边界
  → History / Audit：长期证据"""
    text = replace_once(text, old_diagram, new_diagram, label=rel)
    save(rel, text)


def align_data_view() -> None:
    rel = "04-系统架构/数据视图.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    replacements = {
        "| 工程文档 | engineering.project；ProjectDocument Schema | 创建、修订、校验、发布引用；业务逻辑定义属于工程语义；sidecar 不进入 ProjectDocument |":
        "| 工程文档 | engineering.project；ProjectDocument Schema | 创建、修订、校验、发布引用；业务逻辑聚合是 Industrial Application Instance 的工程投影；sidecar 不进入 ProjectDocument |",
        "| 包、发布与部署 | package/release/deployment | 清单、完整性、批准、业务逻辑发布输入、部署计划、执行和回滚证据 |":
        "| 包、发布与部署 | package/release/deployment | Release Baseline、RuntimeSnapshot、RuntimePackage、完整性、部署/装载/接纳/激活和回滚证据；业务逻辑运行计划仅为其中的内部投影 |",
        "- 业务逻辑定义必须处于 ProjectDocument 的工程语义闭包中，并与工程修订、模型引用、校验和发布保持一致。":
        "- 业务逻辑聚合必须作为 Industrial Application Instance 的工程投影处于 ProjectDocument 语义闭包中，并与工程修订、模型引用、校验和发布保持一致；不得建立独立业务逻辑工程根。",
        "6. Action 的发送、外部接受、拒绝、超时、未知和完成结果必须区分，不得合并为单一成功状态。":
        "6. Action Request/Execution、Command Request/Execution/Result、受控写入生命周期和外部控制结果必须分离；不得把发送、外部接收、Applied、Command Succeeded 或 Action Succeeded 合并为单一成功状态。",
    }
    for old, new in replacements.items():
        text = replace_once(text, old, new, label=rel)
    old_diagram = """Huayan 模型体系语义
        ↓ 引用
业务逻辑定义
  ├─ 属于 ProjectDocument 工程语义
  ├─ 参与工程修订、引用和校验
  └─ 引用受控模板、业务节点、工业对象和 Action
        ↓ 发布转换
业务逻辑发布输入
  ├─ 与固定工程修订和依赖闭包绑定
  └─ 只读装载
        ↓ Runtime
业务逻辑运行实例
  ├─ 当前状态、步骤、等待、重试和结果
  └─ 产生业务逻辑执行轨迹
        ↓
运行投影、诊断、历史和审计"""
    new_diagram = """Huayan 模型体系语义
        ↓
Industrial Application Definition / Instance
  └─ 业务逻辑聚合：Trigger / Condition / Rule / Action / Action Plan
        ↓ ProjectDocument 工程投影、修订、引用和校验
Release Baseline
        ↓ 派生
RuntimeSnapshot
  └─ 业务逻辑只读运行计划
        ↓ 封装
RuntimePackage
        ↓ Deployment / Load / Admission / Activation
业务逻辑运行实例
  ├─ 当前状态、步骤、等待、重试和结果
  └─ 产生业务逻辑执行轨迹
        ↓
运行投影、诊断、历史和审计"""
    text = replace_once(text, old_diagram, new_diagram, label=rel)
    save(rel, text)


def align_core_architecture() -> None:
    rel = "04-系统架构/模型驱动核心架构.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "业务逻辑引擎是该主链中的目标能力：它把已经进入工程语义的对象、事件、条件、Action 和其他平台能力组织为系统级业务过程，并沿用同一修订、校验、发布、装载和诊断事实链。它不是脱离 ProjectDocument 的第二工程模型，也不预先等同于独立部署单元。",
        "业务逻辑引擎是该主链中的目标能力：它把 Industrial Application Definition / Instance 中的 Trigger、Condition、Rule、Action、Action Plan 与对象角色和绑定组织为系统级业务过程，并沿用同一修订、校验、发布、装载和诊断事实链。“业务逻辑定义”只是该行为编排的产品/软件聚合称谓，不是脱离工业应用模型的第二工程模型，也不预先等同于独立部署单元。",
        label=rel,
    )
    text = replace_once(
        text,
        "| 业务逻辑语义 | 保持业务逻辑定义与工业对象、对象行为、触发、条件、Action、模板和发布引用一致 | 现场协议会话、PLC 扫描周期和安全联锁 |",
        "| 业务逻辑语义 | 保持 Industrial Application Definition / Instance 中行为编排与对象、Trigger、Condition、Rule、Action、Action Plan、模板和发布引用一致 | 建立独立业务逻辑模型、现场协议会话、PLC 扫描周期和安全联锁 |",
        label=rel,
    )
    text = replace_once(
        text,
        "| 发布转换 | 从已校验工程形成版本绑定的发布输入和执行投影，包括业务逻辑运行所需的只读发布语义 | 绕过校验直接写入运行态 |",
        "| 发布转换 | 从已校验工程形成 Release Baseline，派生 RuntimeSnapshot 并封装 RuntimePackage；业务逻辑运行计划是快照内部只读投影 | 绕过校验直接写入运行态、建立独立业务逻辑发布包 |",
        label=rel,
    )
    text = replace_once(
        text,
        "| 运行解释 | 为 Runtime 提供稳定、只读的已发布语义，并使业务状态、步骤和诊断可关联工程定义 | 现场协议会话、最终控制许可、功能安全 |",
        "| 运行解释 | 为 Runtime 提供已接纳 RuntimePackage 及其 RuntimeSnapshot，并使业务状态、步骤和诊断可追溯 Release Baseline 与工程定义 | 直接装载可变 ProjectDocument、现场协议会话、最终控制许可、功能安全 |",
        label=rel,
    )
    old_chain = """业务目标与用户任务
  → Huayan 模型体系语义
  → ProjectDocument 工程语义
      ├─ 工业对象、页面、数据、Binding、Action
      ├─ 业务逻辑定义
      └─ 监测定义与发布引用
  → 校验与仿真
  → 版本绑定发布输入
  → Runtime 装载
  → 业务逻辑运行实例与其他运行实例
  → 状态、结果、诊断、历史和审计"""
    new_chain = """业务目标与用户任务
  → Huayan 模型体系语义
  → Industrial Application Definition / Instance
      ├─ 对象角色、页面、数据和 Binding
      ├─ Trigger / Condition / Rule / Action / Action Plan
      └─ 监测定义与发布引用
  → ProjectDocument 工程投影、校验与仿真
  → Release Baseline
  → RuntimeSnapshot
  → RuntimePackage
  → Runtime Deployment / Load / Admission / Activation
  → 业务逻辑运行实例与其他运行实例
  → 状态、结果、诊断、历史和审计"""
    text = replace_once(text, old_chain, new_chain, label=rel)
    text = replace_once(
        text,
        "5. Runtime 只装载经过批准的工程或制品投影；Runtime Engine 创建业务逻辑运行实例，并把状态、步骤、故障和诊断作为独立运行事实反馈。",
        "5. 生产 Runtime 只装载已接纳 RuntimePackage，并从其 RuntimeSnapshot 创建业务逻辑运行实例；状态、步骤、故障和诊断作为独立运行事实反馈，ProjectDocument 仅保留发布来源和追踪关系。",
        label=rel,
    )
    text = replace_once(
        text,
        "业务节点只提供可复用业务能力，不得携带客户协议地址、生产凭据、现场实例或绕过 Action/Adapter 的设备写入。",
        "业务节点只提供可复用业务能力，不得携带客户协议地址、生产凭据、现场实例，也不得绕过 Action → Command Request/受控属性写入 → Adapter 的正式路径。",
        label=rel,
    )
    save(rel, text)


def align_designer_architecture() -> None:
    rel = "04-系统架构/Designer架构.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    section = """## 业务逻辑模型归属

Designer 中的“业务逻辑定义”是 Industrial Application Definition / Instance 行为编排的编辑聚合：可复用结构属于 Industrial Application Definition 或版本化模板/资产，工程对象选择、成员绑定和工程特定参数属于 Industrial Application Instance。Designer 不维护独立业务逻辑工程根，也不复制 Trigger、Condition、Rule、Action、Action Plan 或对象 Command 的语义。

发布准备从已验证工程形成 Release Baseline、RuntimeSnapshot 和 RuntimePackage。Designer 可以编排和呈现构建任务，但生产 Runtime 不直接装载 Designer 工作副本或可变 ProjectDocument。

"""
    text = replace_once(text, "## 模块边界\n", section + "## 模块边界\n", label=rel)
    text = replace_once(
        text,
        "- 输出：工程命令和修订、业务逻辑定义、校验问题、仿真结果、差异与影响摘要、发布请求、审计关联和明确成功/失败结果。",
        "- 输出：工程命令和修订、Industrial Application Instance 中的业务逻辑聚合、校验问题、仿真结果、差异与影响摘要、Release Baseline/RuntimePackage 构建请求、审计关联和明确成功/失败结果。",
        label=rel,
    )
    save(rel, text)


def align_runtime_architecture() -> None:
    rel = "04-系统架构/Runtime架构.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "- 输入：已批准的工程/制品引用、业务逻辑发布输入、版本与兼容结果、受控配置、外部数据与质量、用户或系统请求。",
        "- 输入：已接纳 RuntimePackage 及其 RuntimeSnapshot、Release Baseline/工程修订追踪、受控部署配置、外部数据与质量、用户或系统 Action Request。",
        label=rel,
    )
    text = replace_once(
        text,
        "1. 核验制品身份、完整性、工程版本、业务逻辑发布输入、依赖、配置边界和兼容结果。",
        "1. 核验 RuntimePackage 身份、完整性、其 RuntimeSnapshot、Release Baseline、工程修订追踪、锁定依赖、配置边界和兼容结果。",
        label=rel,
    )
    text = replace_once(
        text,
        "3. 建立工程运行上下文、业务逻辑计划、Binding、监测和 Adapter 配置，再启动批准能力。",
        "3. 从 RuntimeSnapshot 建立工程运行上下文、业务逻辑运行计划、Binding、监测和 Adapter 配置，再启动批准能力；不得回读可变 ProjectDocument 补齐语义。",
        label=rel,
    )
    text = replace_once(
        text,
        "4. 业务逻辑发布输入必须不可变、版本绑定且与工程修订可追踪；未验证脚本、QML 或动态库不得作为默认运行内容。",
        "4. 业务逻辑运行计划必须是 RuntimeSnapshot 内部不可变投影，并随 RuntimePackage 版本绑定、可追溯 Release Baseline 和工程修订；不得形成独立旁路包。",
        label=rel,
    )
    text = replace_once(
        text,
        "外部数据经 Adapter 进入受控运行边界，保留来源、时间、质量和错误状态；binding 将运行值映射到工程对象；Event/Rule 提供触发和条件；engine 创建并推进业务逻辑运行实例；Action 协调受控请求；monitor 管理告警、实时趋势、业务状态投影和诊断；history 与 audit 保存长期事实。",
        "外部数据经 Adapter 进入受控运行边界，保留来源、时间、质量和错误状态；binding 将运行值映射到工程对象；Event/Rule 提供触发和条件；engine 创建并推进业务逻辑运行实例；Action 协调受控请求。Invoke Command Action 形成 Command Request 并跟踪 Command Execution/Result，受控属性写入使用独立写入生命周期，Adapter 只映射已经解析的 Command 或写入；monitor、history 与 audit 保持各自事实。",
        label=rel,
    )
    save(rel, text)


def align_designer_detail() -> None:
    rel = "05-软件设计/Designer核心详细设计.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    section = """## 业务逻辑工程投影

Designer 业务逻辑编辑器操作 Industrial Application Definition / Instance 的行为编排投影，而不是独立业务逻辑模型。Trigger、Condition、Rule、Action、Action Plan、对象角色和工程绑定仍由统一模型语义拥有；业务逻辑画布、节点和连接只是受控编辑表示。

可复用业务结构进入 Industrial Application Definition 或版本化模板/资产；具体对象分配、成员绑定和工程特定配置进入 Industrial Application Instance。保存、撤销、校验和迁移必须保持这一所有权边界。

"""
    text = replace_once(text, "## 逻辑分层\n", section + "## 逻辑分层\n", label=rel)
    text = replace_once(
        text,
        "发布请求绑定工程修订、目标配置、锁定资产依赖和验证结果。PackageBuildPort 返回任务 ID、阶段、四级问题、制品身份或失败。Designer 只呈现和编排，不在 QML 中组装 RuntimePackage。",
        "发布请求绑定工程修订、目标配置、锁定模型/本体/资产依赖和验证结果，先形成 Release Baseline，再派生 RuntimeSnapshot 并构建 RuntimePackage。PackageBuildPort 返回任务 ID、阶段、四级问题、RuntimePackage 身份或失败；Designer 只呈现和编排，不在 QML 中组装运行包。",
        label=rel,
    )
    save(rel, text)


def align_logic_detail() -> None:
    rel = "05-软件设计/业务逻辑引擎详细设计.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    section = """## 与工业应用模型的映射

本文所称“业务逻辑定义”是 Industrial Application Definition / Instance 中行为编排的产品与软件聚合称谓，不是新的领域模型、第三核心语义域或第二工程根。

- Trigger、Condition、Rule、Action、Action Plan 及其正式引用由《Huayan 模型体系设计》拥有；
- 可复用结构、参数入口和默认编排属于 Industrial Application Definition 或版本化模板/资产；
- 工程对象分配、成员绑定和工程特定配置属于 Industrial Application Instance；
- 画布节点、连线、运行计划和代码类型是受控表示，不获得独立产品语义所有权。

"""
    text = replace_once(text, "## 核心原则\n", section + "## 核心原则\n", label=rel)
    text = replace_once(
        text,
        "1. 业务逻辑属于统一工程语义和发布链，不建立第二工程根模型。",
        "1. 业务逻辑是工业应用行为编排的聚合表示，属于 Industrial Application Definition / Instance 与统一工程/发布链，不建立第二工程根模型。",
        label=rel,
    )
    text = replace_once(
        text,
        "8. 设备写入和敏感服务调用必须进入完整 ActionRequest/Adapter 管道。",
        "8. 设备 Command 必须经 Action Request/Execution 形成 Command Request 并跟踪 Command Execution/Result；受控属性写入使用独立写入生命周期，二者再经 Adapter 进入外部边界。",
        label=rel,
    )
    text = replace_once(
        text,
        "具体是否内嵌、引用或使用子 Schema，由 ProjectDocument 机器契约任务决定。正式文档不得维护第二份字段表或具体工程实例。",
        "具体持久化可以内嵌、引用或使用子 Schema，但必须保持 Industrial Application Definition / Instance 的语义所有权。正式文档不得维护第二份字段表、独立业务逻辑根或具体工程实例。",
        label=rel,
    )
    text = replace_once(
        text,
        "4. 形成 Runtime 可只读装载的业务逻辑发布输入或运行计划。",
        "4. 从 Release Baseline 派生 RuntimeSnapshot，并在其中形成业务逻辑只读运行计划。",
        label=rel,
    )
    text = replace_once(
        text,
        "5. 关联工程修订、业务逻辑摘要、依赖、目标能力、验证结果和回滚入口。",
        "5. 将 RuntimeSnapshot 封装为 RuntimePackage，关联工程修订、业务逻辑摘要、锁定依赖、目标能力、验证结果和回滚入口。",
        label=rel,
    )
    text = replace_once(
        text,
        "Runtime 装载业务逻辑时：",
        "Runtime 从已接纳 RuntimePackage 的 RuntimeSnapshot 装载业务逻辑运行计划时：",
        label=rel,
    )
    old_action = """业务逻辑节点
  → ActionRequest
  → 身份、权限、版本、参数和重放校验
  → Huayan 业务前置条件与获批准确认
  → Adapter 映射
  → PLC/DCS/SIS/设备控制器最终许可和执行
  → 接受、拒绝、失败、超时、未知或完成结果
  → 运行实例、投影、诊断和审计"""
    new_action = """业务逻辑节点
  → Action Request / Action Execution
  → 身份、权限、版本、参数和重放校验
  ├─ Invoke Command
  │    → Command Request
  │    → Command Accepted / Rejected
  │    → Command Execution / Result
  └─ Controlled Property Write
       → Requested / Rejected / Accepted / Applied / Failed / OutcomeUnknown
  → Adapter 映射已解析的 Command 或受控写入
  → PLC/DCS/SIS/设备控制器最终许可和执行
  → Action 按自身完成条件形成 Action Result
  → 运行实例、投影、诊断和审计"""
    text = replace_once(text, old_action, new_action, label=rel)
    save(rel, text)


def align_runtime_detail() -> None:
    rel = "05-软件设计/Runtime核心详细设计.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "1. Runtime 只读装载已批准、完整、兼容且版本绑定的发布输入。",
        "1. 生产 Runtime 只读装载已接纳、完整、兼容且版本绑定的 RuntimePackage，并执行其中的 RuntimeSnapshot；不得直接装载可变 ProjectDocument。",
        label=rel,
    )
    text = replace_once(
        text,
        "装载以不可变候选制品开始：",
        "装载以不可变 RuntimePackage 候选开始：",
        label=rel,
    )
    text = replace_once(
        text,
        "1. 识别制品、工程修订、目标环境和部署配置引用。",
        "1. 识别 RuntimePackage、RuntimeSnapshot、Release Baseline、工程修订追踪、目标环境和部署配置引用。",
        label=rel,
    )
    text = replace_once(
        text,
        "3. 解析为不可变运行计划，不执行未登记脚本、QML 或动态库。",
        "3. 从 RuntimeSnapshot 解析不可变运行计划，不回读可变 ProjectDocument，也不执行未登记脚本、QML 或动态库。",
        label=rel,
    )
    text = replace_once(
        text,
        "Binding 求值要求确定性输入快照、类型检查、质量传播、循环/深度保护和可观测耗时。目标属性不可写或依赖失效时产生可定位诊断。向外部写入的 Binding 不得绕过 ActionRequest 管道。",
        "Binding 求值要求确定性输入快照、类型检查、质量传播、循环/深度保护和可观测耗时。目标属性不可写或依赖失效时产生可定位诊断。向外部写入的 Binding 不得绕过 Controlled Property Write Action 及其独立写入生命周期。",
        label=rel,
    )
    old_steps = """1. UI、规则或外部授权调用方提出 ActionRequest。
2. 解析运行实例、目标、动作定义、参数、预期状态和幂等/关联标识。
3. 验证主体、角色、最小权限、会话状态、输入、版本和重放边界。
4. 执行 Huayan 侧前置条件、互锁引用和获授权确认。
5. 通过受控 Adapter 把请求映射到外部控制边界。
6. 外部 PLC/DCS/SIS/设备控制器进行最终许可和执行。
7. 收集接受、拒绝、失败、超时、未知或完成结果与反馈证据。
8. 更新运行投影、诊断和审计关联；不得把发送成功表述为设备动作完成。"""
    new_steps = """1. UI、Rule 或获授权调用方提出 Action Request，并建立 Action Execution。
2. 解析运行实例、目标、Action 定义、参数、预期状态和幂等/关联标识。
3. 验证主体、角色、最小权限、会话状态、输入、版本和重放边界。
4. 执行 Huayan 侧前置条件、互锁引用和获授权确认。
5. Invoke Command Action 形成 Command Request，并跟踪 Command 的接受/拒绝、执行和结果；Controlled Property Write Action 进入独立写入生命周期。
6. Adapter 只把已解析的 Command 或受控写入映射到外部控制边界。
7. 外部 PLC/DCS/SIS/设备控制器进行最终许可和执行。
8. 收集 Command、写入和外部反馈证据，按 Action 自身权威完成条件形成 Action Result。
9. 更新运行投影、诊断和审计关联；不得把 Action Accepted、发送成功、外部接收或写入 Applied 混同为设备 Command 成功。"""
    text = replace_once(text, old_steps, new_steps, label=rel)
    save(rel, text)


def align_designer_ux() -> None:
    rel = "06-体验设计/Designer交互设计入口.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "业务逻辑工作区用于设计、配置、校验和仿真业务逻辑。用户编辑的是业务目标、工程对象、触发、条件、步骤、等待、超时、失败和人工参与，不是底层“引擎代码”。",
        "业务逻辑工作区用于设计、配置、校验和仿真 Industrial Application Definition / Instance 中的行为编排聚合。用户编辑的是业务目标、对象角色与工程绑定、Trigger、Condition、Rule、Action、Action Plan、等待、失败和人工参与，不是底层“引擎代码”或独立业务模型。",
        label=rel,
    )
    text = replace_once(
        text,
        "离线工程是基线。在线模式先满足只读诊断与受控发布，不允许任意热修改。Action 配置显式呈现参数、互锁、权限、协议写入、结果和审计；业务逻辑中的敏感动作同样进入完整 Action/Adapter 管道，画布节点不得直连协议客户端。",
        "离线工程是基线。在线模式先满足只读诊断与受控发布，不允许任意热修改。Action 配置显式呈现参数、互锁、权限、结果和审计；Invoke Command Action 必须形成 Command Request 并显示 Command 结果，Controlled Property Write 必须显示独立写入状态，之后才由 Adapter 映射到外部边界。画布节点不得直连协议客户端。",
        label=rel,
    )
    save(rel, text)


def align_runtime_ux() -> None:
    rel = "06-体验设计/Runtime交互设计入口.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "启动过程展示版本、工程/配置修订、业务逻辑发布内容和装载阶段。Schema、引用、资产、业务节点、依赖或兼容失败时失败关闭，保留可定位诊断；窗口出现或进程存在不等于运行就绪。",
        "启动过程展示 RuntimePackage、RuntimeSnapshot、Release Baseline/工程修订追踪、部署配置和装载/接纳/激活阶段。完整性、引用、资产、业务节点、依赖或兼容失败时失败关闭；窗口出现或进程存在不等于运行就绪。",
        label=rel,
    )
    text = replace_once(
        text,
        "业务逻辑发布输入未验证、版本不兼容或存在未知节点时，不得降级为部分运行或隐式跳过。",
        "RuntimePackage 中的业务逻辑运行投影未验证、版本不兼容或存在未知节点时，不得降级为部分运行或隐式跳过；Runtime 不得直接读取可变工程补齐内容。",
        label=rel,
    )
    text = replace_once(
        text,
        "动作交互按顺序呈现用户/权限、对象、目标值/影响、确认、Runtime/Backend 判定、外部联锁结果、执行结果和审计。业务逻辑中的动作同样进入完整 Action/Adapter 管道，不允许无限重试或从 QML 直连设备/协议。",
        "动作交互按顺序呈现 Action Request/Execution、用户/权限、对象、目标值/影响和确认。Invoke Command Action 必须继续呈现 Command Request、Command 接受/拒绝、Command Execution/Result；Controlled Property Write 呈现独立写入生命周期；随后展示 Adapter 映射、外部联锁、Action Result 和审计。QML 不得直连设备/协议。",
        label=rel,
    )
    save(rel, text)


def align_user_guides() -> None:
    rel = "12-用户文档/Designer用户指南.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "7. 发布固定工程修订、资产/依赖和版本证据，供 Runtime 只读装载。",
        "7. 发布先固定 Release Baseline，再派生 RuntimeSnapshot 并构建 RuntimePackage，供生产 Runtime 只读装载；Runtime 不直接装载 Designer 工作副本。",
        label=rel,
    )
    text = replace_once(
        text,
        "- 发布：固定可追踪工程修订，执行适用测试/制品规则；发布成功不由界面提示单独证明。",
        "- 发布：固定 Release Baseline，派生 RuntimeSnapshot 并构建 RuntimePackage；构建、部署、接纳和激活分别留证，成功不由界面提示单独证明。",
        label=rel,
    )
    save(rel, text)

    rel = "12-用户文档/Runtime操作指南.md"
    text = prepare(ZH / rel, *DOC_META[rel])
    text = replace_once(
        text,
        "指导运行操作员在批准版本和部署边界内装载工程、观察状态、诊断异常并执行获授权动作。",
        "指导运行操作员在批准版本和部署边界内装载已接纳 RuntimePackage、观察状态、诊断异常并执行获授权 Action/Command。",
        label=rel,
    )
    text = replace_once(
        text,
        "覆盖 Runtime 启动前检查、工程装载、运行状态、数据/绑定/动作/规则/告警/趋势协作、诊断、恢复和退出。",
        "覆盖 Runtime 启动前检查、RuntimePackage 装载与接纳、运行状态、数据/Binding/Action/Command/规则/告警/趋势协作、诊断、恢复和退出。",
        label=rel,
    )
    text = replace_once(
        text,
        "确认版本、制品摘要、支持环境、部署配置、工程发布包、权限、外部连接责任、已知限制和回滚入口。仅使用经 Designer 发布并通过版本验证的工程；不要直接编辑发布包或把未验证样例用于生产。",
        "确认版本、RuntimePackage 摘要、RuntimeSnapshot/Release Baseline 追踪、支持环境、部署配置、权限、外部连接责任、已知限制和回滚入口。仅使用经发布链构建并通过接纳校验的 RuntimePackage；不要直接编辑运行包或把未验证样例用于生产。",
        label=rel,
    )
    text = replace_once(
        text,
        "2. 核对产品版本、工程修订、配置修订和环境标识。\n3. Runtime 以只读方式装载发布工程，执行 Schema、引用、资产/依赖和兼容校验。",
        "2. 核对产品版本、RuntimePackage、RuntimeSnapshot、Release Baseline/工程修订追踪、配置修订和环境标识。\n3. Runtime 以只读方式装载 RuntimePackage 并执行完整性、引用、资产/依赖和兼容校验，不直接装载可变 ProjectDocument。",
        label=rel,
    )
    text = replace_once(
        text,
        "4. 通过 Runtime/Backend 受控动作链。\n5. 接受外部 PLC/DCS/SIS 的许可、联锁和保护结果。\n6. 记录请求、判定、执行、结果和失败原因。",
        "4. 通过 Runtime/Backend 提交 Action Request；Invoke Command Action 形成 Command Request，受控属性写入进入独立写入生命周期。\n5. Adapter 映射已解析的 Command 或写入，并接受外部 PLC/DCS/SIS 的许可、联锁和保护结果。\n6. 分别记录 Action、Command/写入、外部判定、执行结果和失败原因。",
        label=rel,
    )
    save(rel, text)


def validate_content() -> None:
    required_by_file = {
        "03-需求规格/软件需求.md": ["RuntimePackage", "Command Request", "独立写入生命周期"],
        "04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md": ["不是新的模型类型", "Action、Command 与 Adapter 边界", "生产 Runtime 只消费已接纳 RuntimePackage"],
        "04-系统架构/逻辑视图.md": ["Industrial Application Definition / Instance", "Invoke Command → Command Request", "RuntimePackage"],
        "04-系统架构/数据视图.md": ["RuntimeSnapshot", "RuntimePackage", "不得建立独立业务逻辑工程根"],
        "04-系统架构/Runtime架构.md": ["已接纳 RuntimePackage", "Command Request", "受控属性写入"],
        "05-软件设计/业务逻辑引擎详细设计.md": ["与工业应用模型的映射", "Command Request", "RuntimeSnapshot"],
        "05-软件设计/Runtime核心详细设计.md": ["不得直接装载可变 ProjectDocument", "Command Execution/Result", "Controlled Property Write"],
        "12-用户文档/Runtime操作指南.md": ["RuntimePackage", "Action Request", "Command Request"],
    }
    for rel, required in required_by_file.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        missing = [value for value in required if value not in text]
        if missing:
            raise RuntimeError(f"{rel}: required alignment missing: {missing}")

    forbidden = {
        "03-需求规格/软件需求.md": ["完整 ActionRequest/Adapter 管道", "Runtime 必须验证待装载工程及其依赖"],
        "04-系统架构/Runtime架构.md": ["已批准的工程/制品引用、业务逻辑发布输入", "Adapter 映射\n  → PLC"],
        "05-软件设计/业务逻辑引擎详细设计.md": ["设备写入和敏感服务调用必须进入完整 ActionRequest/Adapter 管道"],
        "12-用户文档/Runtime操作指南.md": ["Runtime 以只读方式装载发布工程"],
    }
    for rel, values in forbidden.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        present = [value for value in values if value in text]
        if present:
            raise RuntimeError(f"{rel}: obsolete wording remains: {present}")


def main() -> None:
    align_business_architecture()
    align_system_requirements()
    align_software_requirements()
    align_adr()
    align_logical_view()
    align_data_view()
    align_core_architecture()
    align_designer_architecture()
    align_runtime_architecture()
    align_designer_detail()
    align_logic_detail()
    align_runtime_detail()
    align_designer_ux()
    align_runtime_ux()
    align_user_guides()
    validate_content()
    print(f"aligned {len(DOC_META)} documents")


if __name__ == "__main__":
    main()
