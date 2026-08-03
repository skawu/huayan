#!/usr/bin/env python3
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ZH = ROOT / "docs/zh-CN"
DATE = "2026-08-03"
TRACE_IDS = ("#1209", "#1216")

DOC_META = {
    "02-产品定义/Huayan产品定义.md": ("1.1", "产品负责人", "统一产品定义中的 RuntimePackage 生产装载语义"),
    "02-产品定义/产品边界与非目标.md": ("1.2", "产品负责人", "明确工程与 RuntimePackage 的产品责任边界"),
    "02-产品定义/产品能力地图.md": ("1.2", "产品负责人", "统一 Runtime 执行能力的发布运行事实链"),
    "02-产品定义/场景架构总览.md": ("1.1", "产品负责人", "统一现场运行场景的 RuntimePackage 输入"),
    "02-产品定义/业务架构总览.md": ("1.3", "产品负责人", "明确运行实例源于已接纳 RuntimePackage"),
    "03-需求规格/利益相关方需求.md": ("1.2", "需求负责人", "统一离线运行需求的 RuntimePackage 验收对象"),
    "04-系统架构/运行视图.md": ("1.1", "架构负责人", "统一发布部署与 RuntimePackage 运行协作"),
    "04-系统架构/部署视图.md": ("1.1", "架构负责人", "明确 Runtime 部署对象与 RuntimePackage 装载边界"),
    "04-系统架构/数据视图.md": ("1.3", "架构负责人", "更新模型基线并统一运行上下文事实名称"),
    "08-安全合规/Huayan威胁模型.md": ("1.1", "安全合规负责人", "区分 AssetPackage、Release Baseline、RuntimeSnapshot 与 RuntimePackage 信任边界"),
    "10-测试验收/系统测试规格.md": ("1.1", "测试负责人", "分离 AssetPackage、RuntimePackage 与 CPack 软件产品包测试对象"),
    "10-测试验收/L0-L6追踪矩阵.md": ("1.2", "测试负责人", "更新业务逻辑发布运行证据链与已生效设计状态"),
    "12-用户文档/用户文档总览.md": ("1.1", "用户文档负责人", "统一用户入口中的 RuntimePackage 装载语义"),
}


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
    marker = text.find("## 修订记录")
    if marker < 0:
        raise RuntimeError("revision section missing")
    separator = text.find("|---|---|---|---|---|", marker)
    if separator < 0:
        raise RuntimeError("revision table separator missing")
    end = text.find("\n", separator)
    row = f"| {revision} | {DATE} | {summary} | {owner} | 项目负责人 |\n"
    return text[: end + 1] + row + text[end + 1 :]


def prepare(rel: str) -> str:
    path = ZH / rel
    revision, owner, summary = DOC_META[rel]
    text = path.read_text(encoding="utf-8")
    text = replace_meta(text, "document_revision", f'"{revision}"')
    text = replace_meta(text, "approved_on", DATE)
    text = replace_meta(text, "effective_on", DATE)
    text = replace_meta(text, "last_reviewed", DATE)
    text = add_trace_links(text)
    text = append_revision(text, revision, owner, summary)
    return text


def replace_once(text: str, old: str, new: str, rel: str) -> str:
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"{rel}: expected one occurrence of {old!r}, got {count}")
    return text.replace(old, new, 1)


def save(rel: str, text: str) -> None:
    (ZH / rel).write_text(text.rstrip() + "\n", encoding="utf-8")


def align_product_definition() -> None:
    rel = "02-产品定义/Huayan产品定义.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| Runtime | 装载并执行已发布工程，负责运行呈现、状态订阅、动作闭环、诊断及现场运行相关能力。 |",
        "| Runtime | 接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，负责运行呈现、状态订阅、动作闭环、诊断及现场运行相关能力；不直接装载可变 ProjectDocument。 |",
        rel,
    )
    save(rel, text)


def align_product_boundary() -> None:
    rel = "02-产品定义/产品边界与非目标.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| 运行与交互 | 通过 Runtime 装载工程，执行运行呈现、数据响应、业务操作、动作闭环和诊断。 |",
        "| 运行与交互 | 通过 Runtime 接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，完成运行呈现、数据响应、业务操作、动作闭环和诊断；工程工作副本只作为发布来源。 |",
        rel,
    )
    save(rel, text)


def align_capability_map() -> None:
    rel = "02-产品定义/产品能力地图.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| Runtime 执行 | 装载工程，执行运行呈现、状态响应、动作闭环、业务逻辑和诊断。 | 部分：Runtime 入口及基础运行能力存在；完整性、稳定性和交付性以测试与发布证据为准。 | `apps/`、`src/runtime/`、测试与发布基线。 |",
        "| Runtime 执行 | 接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，提供运行呈现、状态响应、动作闭环、业务逻辑和诊断；不直接装载可变 ProjectDocument。 | 部分：Runtime 入口及基础运行能力存在，目标 RuntimePackage 链的完整性、稳定性和交付性仍以机器契约、测试与发布证据为准。 | `apps/`、`src/runtime/`、测试与发布基线。 |",
        rel,
    )
    text = replace_once(
        text,
        "2. Designer 负责构建、配置、校验和仿真；Runtime 负责装载、受控执行、运行呈现和诊断，两者不得维护相互矛盾的工程事实。",
        "2. Designer 负责构建、配置、校验和仿真，并经发布链形成 Release Baseline、RuntimeSnapshot 与 RuntimePackage；Runtime 负责接纳 RuntimePackage、受控执行、运行呈现和诊断，两者不得维护相互矛盾的工程事实。",
        rel,
    )
    save(rel, text)


def align_scenario() -> None:
    rel = "02-产品定义/场景架构总览.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| 现场运行 | 由 Runtime 和相关平台能力执行已发布工程，服务授权用户任务。 |",
        "| 现场运行 | 由 Runtime 和相关平台能力接纳 RuntimePackage，执行其 RuntimeSnapshot，服务授权用户任务。 |",
        rel,
    )
    save(rel, text)


def align_business() -> None:
    rel = "02-产品定义/业务架构总览.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| 运行实例 | 已发布工程在批准环境中的运行实体。 | 部署拓扑、进程和配置由系统架构/运维定义。 |",
        "| 运行实例 | 已接纳 RuntimePackage 在批准环境中激活后形成的工业应用运行实体。 | 关联 RuntimeSnapshot、部署与激活证据；部署拓扑、进程和配置由系统架构/运维定义。 |",
        rel,
    )
    save(rel, text)


def align_stakeholder_requirements() -> None:
    rel = "03-需求规格/利益相关方需求.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| HY-STK-008 | target | Runtime 必须在无云服务和外部 AI 时装载并执行已发布工程；外部 AI 不得取得运行控制权。 | HY-PROD-BOUND-001；#991 D5-2 | 离线运行验收、权限与数据流审查 | HY-SYS-005、HY-SYS-012、HY-SYS-015 |",
        "| HY-STK-008 | target | Runtime 必须在无云服务和外部 AI 时接纳并装载 RuntimePackage、执行其中的 RuntimeSnapshot；不得直接装载可变 ProjectDocument，外部 AI 不得取得运行控制权。 | HY-PROD-BOUND-001；#991 D5-2 | 离线 RuntimePackage 装载与运行验收、权限与数据流审查 | HY-SYS-005、HY-SYS-012、HY-SYS-015 |",
        rel,
    )
    save(rel, text)


def align_runtime_view() -> None:
    rel = "04-系统架构/运行视图.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| 发布部署 | 固化版本、工程、依赖、验证、配置与回滚入口 | 未验证制品和不兼容工程失败关闭 |",
        "| 发布部署 | 从固定工程修订形成 Release Baseline，派生 RuntimeSnapshot 并构建、部署 RuntimePackage | 未验证 RuntimePackage、依赖或目标环境不兼容时失败关闭 |",
        rel,
    )
    text = replace_once(
        text,
        "| 现场运行 | Runtime 装载发布工程，绑定、执行、监测和诊断 | 无云/AI 可运行；外部控制系统保持最终约束 |",
        "| 现场运行 | Runtime 接纳并装载 RuntimePackage，执行其中 RuntimeSnapshot 的绑定、行为与监测投影 | 无云/AI 可运行；外部控制系统保持最终约束 |",
        rel,
    )
    text = replace_once(
        text,
        "2. package、release 和 deployment 能力形成版本绑定的可交付与可回滚基线。",
        "2. package、release 和 deployment 能力从固定工程修订形成 Release Baseline，派生 RuntimeSnapshot，构建 RuntimePackage，并管理部署、接纳、激活与回滚证据。",
        rel,
    )
    text = replace_once(
        text,
        "3. Runtime 验证并装载已发布工程；engine、binding、monitor 按 ADR-HY-007 协作。",
        "3. Runtime 验证并接纳 RuntimePackage，从其 RuntimeSnapshot 建立运行上下文；engine、binding、monitor 按 ADR-HY-007 协作，不回读可变 ProjectDocument 补齐语义。",
        rel,
    )
    save(rel, text)


def align_deployment_view() -> None:
    rel = "04-系统架构/部署视图.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| Runtime | Qt 图形/运行应用 | 装载已发布工程；无云和外部 AI 可运行 |",
        "| Runtime | Qt 图形/运行应用 | 接纳并装载 RuntimePackage、执行其中的 RuntimeSnapshot；无云和外部 AI 可运行，不直接装载可变 ProjectDocument |",
        rel,
    )
    save(rel, text)


def align_data_view() -> None:
    rel = "04-系统架构/数据视图.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| 工程运行状态 | runtime.engine/binding/monitor | 已发布工程的运行上下文、绑定、监测与诊断；不冒充工程持久化事实 |",
        "| 工业应用运行状态 | runtime.engine/binding/monitor | 已接纳 RuntimePackage 激活后基于 RuntimeSnapshot 建立的运行上下文、绑定、监测与诊断；不冒充工程持久化事实 |",
        rel,
    )
    text = replace_once(
        text,
        "- current：模型体系 V1.1、ProjectDocument 唯一机器源、兼容 Schema 和部分数据/存储代码存在；业务逻辑聚合、运行实例和执行轨迹的完整机器契约尚未建立。",
        "- current：《Huayan 模型体系设计》0.13、ProjectDocument 唯一机器源、兼容 Schema 和部分数据/存储代码存在；业务逻辑聚合、RuntimeSnapshot/RuntimePackage、运行实例和执行轨迹的完整机器契约仍需按实现证据逐项建立。",
        rel,
    )
    save(rel, text)


def align_threat_model() -> None:
    rel = "08-安全合规/Huayan威胁模型.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "- 工程事实、模型、资产包、发布修订和兼容关系。",
        "- 工程事实、模型、AssetPackage、Release Baseline、RuntimeSnapshot、RuntimePackage 及其版本和兼容关系。",
        rel,
    )
    text = replace_once(
        text,
        "| B1 工程导入 | 外部工程、模板、资产包 | Designer 文档会话 |",
        "| B1 工程与资产导入 | 外部工程、Template、Sample Project、AssetPackage | Designer 文档会话与隔离资产候选 |",
        rel,
    )
    text = replace_once(
        text,
        "| B2 发布交接 | 可编辑工程状态 | 固定工程修订与发布产物 |",
        "| B2 发布交接 | 可编辑 ProjectDocument 工作副本与未锁定依赖 | 固定工程修订、Release Baseline、RuntimeSnapshot 与 RuntimePackage 构建链 |",
        rel,
    )
    text = replace_once(
        text,
        "| B3 运行装载 | 文件、配置、扩展 | Runtime 只读装载与执行 |",
        "| B3 运行装载 | RuntimePackage 候选、部署配置、扩展与外部资源 | RuntimePackage 验证、Admission、Activation 与 RuntimeSnapshot 只读执行 |",
        rel,
    )
    boundary = """## 包与发布信任边界\n\n- AssetPackage 只承载资产、资源、依赖和兼容声明，进入工程前必须隔离、验证和登记；不得作为生产 Runtime 输入。\n- RuntimePackage 是生产 Runtime 的唯一运行交付容器；ProjectDocument、固定工程修订、Release Baseline 和 RuntimeSnapshot 均不得绕过包构建与 Admission 直接进入生产执行。\n- CPack 软件产品安装/分发包承载 Huayan 软件自身，不等于工业应用 RuntimePackage；软件安装成功不证明某个 RuntimePackage 已接纳或激活。\n- 相同显示名称或版本字符串不能替代各对象的稳定身份、摘要、来源和完整性证据。\n\n"""
    text = replace_once(text, "## 威胁目录\n", boundary + "## 威胁目录\n", rel)
    text = replace_once(
        text,
        "| HY-THR-002 | 工程、资产、插件或制品被篡改、替换或降级 | B1～B3、B6、B8 | 来源、摘要/签名能力、版本、兼容、拒绝加载 | HY-SEC-005、012 |",
        "| HY-THR-002 | 工程、AssetPackage、RuntimePackage、扩展或软件产品包被篡改、替换、混淆或降级 | B1～B3、B6、B8 | 来源、稳定身份、摘要/签名能力、版本、兼容、包类型校验、拒绝导入/构建/接纳/加载 | HY-SEC-005、012 |",
        rel,
    )
    save(rel, text)


def align_system_test() -> None:
    rel = "10-测试验收/系统测试规格.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "覆盖 Designer、Runtime、进入版本基线的服务、ProjectDocument 契约、资产与发布包、外部集成和离线部署。",
        "覆盖 Designer、Runtime、进入版本基线的服务、ProjectDocument 契约、AssetPackage、RuntimePackage、CPack 软件产品包、外部集成和离线部署。",
        rel,
    )
    text = replace_once(
        text,
        "系统测试输入必须固定：源 commit、制品与摘要、版本、部署配置、支持环境、工程/资产修订、外部模拟或授权系统、质量预算和适用 requirement ID。输入漂移后原结论不得直接复用。",
        "系统测试输入必须固定：源 commit、软件产品包、AssetPackage/工程修订、Release Baseline、RuntimeSnapshot、RuntimePackage 及各自摘要和版本、部署配置、支持环境、外部模拟或授权系统、质量预算和适用 requirement ID。不同包类型和身份不得互相替代；输入漂移后原结论不得直接复用。",
        rel,
    )
    text = replace_once(
        text,
        "| Runtime | 只读装载、数据/绑定/动作/规则/告警/趋势协作、诊断与恢复 |",
        "| Runtime | 接纳并只读装载 RuntimePackage、执行 RuntimeSnapshot、数据/绑定/动作/规则/告警/趋势协作、诊断与恢复；拒绝 ProjectDocument/AssetPackage 直装 |",
        rel,
    )
    text = replace_once(
        text,
        "| 制品与部署 | 安装树、依赖、许可证/SBOM、干净解包、配置、升级回滚 |",
        "| 制品与部署 | CPack 软件产品包的安装树/依赖/许可证/SBOM/干净解包，与工业应用 RuntimePackage 的构建、完整性、部署、Admission、Activation 和回滚分别验收 |",
        rel,
    )
    save(rel, text)


def align_trace_matrix() -> None:
    rel = "10-测试验收/L0-L6追踪矩阵.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "- 发布输入来源、版本、依赖和装载拒绝测试；",
        "- 固定工程修订 → Release Baseline → RuntimeSnapshot → RuntimePackage 的来源、版本、依赖、构建和装载拒绝测试；",
        rel,
    )
    text = replace_once(
        text,
        "- 版本绑定工程、制品、配置、回滚和诊断证据；",
        "- 版本绑定工程修订、Release Baseline、RuntimeSnapshot、RuntimePackage、部署配置、Admission/Activation、回滚和诊断证据；",
        rel,
    )
    text = replace_once(
        text,
        "本次业务逻辑引擎文档整合完成后，其最高状态为 `designed`；ADR-HY-010、ADR-HY-011 和详细设计仍在评审中时，不得作为已批准 L4 证据。",
        "业务逻辑引擎当前最高状态仍为 `designed`；ADR-HY-010、ADR-HY-011 和相关详细设计现已生效，可作为批准的 L4 设计证据，但不得替代尚未补齐的 L5 实现和 L6 版本验收证据。",
        rel,
    )
    text = replace_once(
        text,
        "C15 建立追踪规则，不宣称现有所有 L0-L6 行已补齐。业务逻辑引擎当前完成 L0～L4 评审基线构建，L5 实现和 L6 发布证据尚未开始或尚未登记。每个版本必须报告总需求、适用、covered、blocked、not-applicable 和孤儿项，且能下钻到证据。",
        "C15 建立追踪规则，不宣称现有所有 L0-L6 行已补齐。业务逻辑引擎当前已形成生效的 L0～L4 设计基线，L5 实现和 L6 发布证据尚未开始或尚未登记。每个版本必须报告总需求、适用、covered、blocked、not-applicable 和孤儿项，且能下钻到证据。",
        rel,
    )
    save(rel, text)


def align_user_overview() -> None:
    rel = "12-用户文档/用户文档总览.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "Huayan 是模型驱动工业应用平台。Designer 用于构建、校验、复用和发布工程；Runtime 装载已发布工程并运行。Huayan 不替代 PLC、DCS、SIS、MES 或其认证安全功能，不承担实时控制、联锁、急停和最终写入许可。",
        "Huayan 是模型驱动工业应用平台。Designer 用于构建、校验、复用和准备发布工程；发布链形成 Release Baseline、RuntimeSnapshot 与 RuntimePackage，Runtime 只装载已接纳 RuntimePackage 并执行其中的 RuntimeSnapshot。Huayan 不替代 PLC、DCS、SIS、MES 或其认证安全功能，不承担实时控制、联锁、急停和最终写入许可。",
        rel,
    )
    text = replace_once(
        text,
        "| 运行操作员 | 打开发布工程、观察状态、诊断并执行获授权动作 | [Runtime 操作指南](Runtime操作指南.md) |",
        "| 运行操作员 | 启动已部署并接纳的 RuntimePackage、观察状态、诊断并执行获授权动作 | [Runtime 操作指南](Runtime操作指南.md) |",
        rel,
    )
    text = replace_once(
        text,
        "获取已验证版本与说明 → 确认角色和目标 → 使用 Designer 构建/校验/发布 → 由 Runtime 只读装载 → 在批准边界内运行与诊断 → 保存版本与验收证据。部署、升级和支持问题按版本文档处理。",
        "获取已验证版本与说明 → 确认角色和目标 → 使用 Designer 构建/校验并形成 Release Baseline → 派生 RuntimeSnapshot、构建与部署 RuntimePackage → 由 Runtime 接纳并只读装载 → 在批准边界内运行与诊断 → 保存版本与验收证据。部署、升级和支持问题按版本文档处理。",
        rel,
    )
    save(rel, text)


def validate_content() -> None:
    required = {
        "02-产品定义/Huayan产品定义.md": ["接纳并装载 RuntimePackage", "不直接装载可变 ProjectDocument"],
        "02-产品定义/产品边界与非目标.md": ["执行其中的 RuntimeSnapshot", "工程工作副本只作为发布来源"],
        "02-产品定义/产品能力地图.md": ["目标 RuntimePackage 链", "Release Baseline、RuntimeSnapshot 与 RuntimePackage"],
        "02-产品定义/场景架构总览.md": ["接纳 RuntimePackage，执行其 RuntimeSnapshot"],
        "02-产品定义/业务架构总览.md": ["已接纳 RuntimePackage 在批准环境中激活"],
        "03-需求规格/利益相关方需求.md": ["离线 RuntimePackage 装载与运行验收"],
        "04-系统架构/运行视图.md": ["RuntimePackage 验证、Admission、Activation", "不回读可变 ProjectDocument"],
        "04-系统架构/部署视图.md": ["接纳并装载 RuntimePackage"],
        "04-系统架构/数据视图.md": ["《Huayan 模型体系设计》0.13", "工业应用运行状态"],
        "08-安全合规/Huayan威胁模型.md": ["包与发布信任边界", "CPack 软件产品安装/分发包"],
        "10-测试验收/系统测试规格.md": ["拒绝 ProjectDocument/AssetPackage 直装", "不同包类型和身份不得互相替代"],
        "10-测试验收/L0-L6追踪矩阵.md": ["RuntimePackage 的来源、版本、依赖、构建和装载拒绝测试", "现已生效"],
        "12-用户文档/用户文档总览.md": ["Runtime 只装载已接纳 RuntimePackage", "构建与部署 RuntimePackage"],
    }
    for rel, terms in required.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        missing = [term for term in terms if term not in text]
        if missing:
            raise RuntimeError(f"{rel}: required alignment missing: {missing}")

    forbidden = {
        "02-产品定义/Huayan产品定义.md": ["Runtime | 装载并执行已发布工程"],
        "02-产品定义/产品边界与非目标.md": ["通过 Runtime 装载工程"],
        "02-产品定义/产品能力地图.md": ["Runtime 执行 | 装载工程"],
        "02-产品定义/场景架构总览.md": ["执行已发布工程"],
        "03-需求规格/利益相关方需求.md": ["装载并执行已发布工程"],
        "04-系统架构/运行视图.md": ["Runtime 装载发布工程", "Runtime 验证并装载已发布工程"],
        "04-系统架构/部署视图.md": ["装载已发布工程"],
        "04-系统架构/数据视图.md": ["模型体系 V1.1", "已发布工程的运行上下文"],
        "12-用户文档/用户文档总览.md": ["Runtime 装载已发布工程", "打开发布工程"],
    }
    for rel, terms in forbidden.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        present = [term for term in terms if term in text]
        if present:
            raise RuntimeError(f"{rel}: obsolete wording remains: {present}")


def main() -> None:
    align_product_definition()
    align_product_boundary()
    align_capability_map()
    align_scenario()
    align_business()
    align_stakeholder_requirements()
    align_runtime_view()
    align_deployment_view()
    align_data_view()
    align_threat_model()
    align_system_test()
    align_trace_matrix()
    align_user_overview()
    validate_content()
    print(f"aligned {len(DOC_META)} upstream and assurance documents")


if __name__ == "__main__":
    main()
