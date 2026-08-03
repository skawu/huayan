#!/usr/bin/env python3
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ZH = ROOT / "docs/zh-CN"
DATE = "2026-08-03"
TRACE_IDS = ("#1209", "#1216")

DOC_META = {
    "05-软件设计/模型与资产详细设计.md": ("1.2", "软件设计负责人", "统一 AssetPackage、工程基线、RuntimeSnapshot 与 RuntimePackage 事实链"),
    "05-软件设计/工程文档模型详细设计.md": ("1.1", "软件设计负责人", "明确 ProjectDocument 只作为发布来源而非 Runtime 装载输入"),
    "05-软件设计/Designer核心详细设计.md": ("1.3", "软件设计负责人", "区分预览工程修订投影与 RuntimeSnapshot"),
    "05-软件设计/Runtime核心详细设计.md": ("1.2", "软件设计负责人", "统一 RuntimePackage 端口、身份与运行装载术语"),
    "06-体验设计/Designer信息架构与页面基线.md": ("1.2", "体验设计负责人", "区分预览工程修订投影与生产 RuntimeSnapshot/RuntimePackage"),
    "11-版本发布/发布构建与制品验证规范.md": ("1.2", "发布负责人", "明确 CPack 软件产品包与工业应用 RuntimePackage 的边界"),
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


def align_assets() -> None:
    rel = "05-软件设计/模型与资产详细设计.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "定义 Huayan 模型定义、组件、模板、示例工程、用户工程、资产包和发布产物的职责、形态、来源、存储、版本、实例化与兼容边界，使模型语义、复用内容、工程事实和运行制品不再混用。",
        "定义 Huayan 模型定义、组件、Template、Sample Project、用户工程、AssetPackage、Release Baseline、RuntimeSnapshot 和 RuntimePackage 的职责、形态、来源、存储、版本、实例化与兼容边界，使模型语义、复用内容、工程事实和运行交付事实不再混用。",
        rel,
    )
    old_rows = """| 资产包 | 资产、资源、依赖和兼容声明的版本化交付容器 | engineering.asset | 导入后登记；选中入口再实例化 | 否 |
| 工程快照 | 固定工程修订及已解析依赖的发布输入 | engineering.project/package | 由发布用例生成 | 作为后续构建输入 |
| 发布产物 | 版本绑定、可验证、可部署或可运行的不可变制品 | package/release | 不回写为工程事实 | 是，由 Runtime 只读装载 |"""
    new_rows = """| AssetPackage | 资产、资源、依赖和兼容声明的版本化分发容器 | engineering.asset | 导入后登记；选中入口再实例化 | 否，不是 RuntimePackage |
| 有效工程基线 | 通过完整校验的固定工程修订及已解析依赖 | engineering.project | 由工程校验形成 | 否，是发布来源 |
| Release Baseline | 锁定工程修订、模型、本体、资产、目标配置和验证结果的不可变发布事实 | package/release | 从有效工程基线形成 | 否，是 RuntimeSnapshot 来源 |
| RuntimeSnapshot | 从 Release Baseline 派生的不可变运行语义快照 | package/release | 由发布转换形成 | 否，是 RuntimePackage 构建输入 |
| RuntimePackage | 面向目标环境封装 RuntimeSnapshot、资源、依赖和完整性证据的不可变运行交付容器 | package/release | 由 RuntimeSnapshot 构建 | 是，经接纳后由 Runtime 只读装载 |"""
    text = replace_once(text, old_rows, new_rows, rel)
    text = replace_once(text, "## 资产包与发布产物", "## AssetPackage、RuntimeSnapshot 与 RuntimePackage", rel)
    old_para = "发布链从固定工程修订开始，解析并锁定资产依赖，生成工程快照或模型束和资源清单，执行完整性、安全、兼容与目标环境验证，再形成版本化发布产物。Runtime 只读装载批准产物，不在线解析任意用户资产，也不从 Designer 可写目录执行内容。"
    new_para = "发布链从有效工程基线开始形成 Release Baseline，锁定工程修订、模型、本体、AssetPackage/资产版本、目标配置和验证结果；再派生 RuntimeSnapshot，并面向目标环境构建 RuntimePackage。生产 Runtime 只读装载已接纳 RuntimePackage，不直接装载 ProjectDocument、工程修订或 AssetPackage，也不从 Designer 可写目录执行内容。"
    text = replace_once(text, old_para, new_para, rel)
    text = replace_once(
        text,
        "资产包版本与 Runtime 发布产物版本是独立维度；不能用资产包版本替代工程修订、产品版本或部署版本。",
        "AssetPackage 版本、工程修订、Release Baseline、RuntimeSnapshot、RuntimePackage、部署版本和 Huayan 软件产品版本是独立维度；任何一项不得替代其他身份或版本。",
        rel,
    )
    text = replace_once(
        text,
        "- 资产、包、工程和发布产物分别版本化，禁止以单一“V1.0”覆盖所有维度。",
        "- 资产、AssetPackage、工程修订、Release Baseline、RuntimeSnapshot、RuntimePackage、部署和软件产品分别版本化，禁止以单一“V1.0”覆盖所有维度。",
        rel,
    )
    text = replace_once(
        text,
        "离线模式必须具备安装资产、用户资产、示例工程、导入包、依赖解析、校验、实例化、工程编辑和本地发布的完整闭环，不依赖云服务、在线市场或运行中的 Backend。",
        "离线模式必须具备安装资产、用户资产、Sample Project、AssetPackage 导入、依赖解析、校验、实例化、工程编辑、Release Baseline、RuntimeSnapshot 和 RuntimePackage 构建的完整闭环，不依赖云服务、在线市场或运行中的 Backend。",
        rel,
    )
    text = replace_once(
        text,
        "联机模式复用同一契约和端口，可增加受认证的目录查询、组织资产同步、版本策略与审计。远端内容先进入本地隔离候选，验证并锁定后才可用于工程；断网不改变已锁定工程和已发布产物的语义。",
        "联机模式复用同一工程语义、资产契约和端口，可增加受认证的目录查询、组织资产同步、发布/运行核对与审计。远端内容先进入本地隔离候选，验证、登记并锁定后才可用于工程；断网不改变已锁定工程、Release Baseline 或 RuntimePackage 的语义。",
        rel,
    )
    text = replace_once(
        text,
        "离线转联机只建立来源映射并上传获授权的资产版本或元数据，不自动上传用户工程、客户数据或现场拓扑。联机转离线必须导出依赖闭包、资源和完整性证据，在隔离环境重新验证后登记。双向转换不得重新分配资产身份或静默选择更高版本。",
        "离线转联机只建立来源映射并上传获授权的资产版本或元数据，不创建第二套在线工程，也不自动上传用户工程、客户数据或现场拓扑。联机转离线必须导出依赖闭包、资源和完整性证据，在隔离环境重新验证后登记。双向转换不得重新分配工程/资产身份、静默选择更高版本或改变既有 Release Baseline/RuntimePackage。",
        rel,
    )
    text = replace_once(
        text,
        "| PackageBuildPort | 发布用例 | package | 固定输入、清单、摘要和构建结果 |\n| PublishedArtifactPort | Runtime、deployment | package/release | 已批准的不可变发布输入 |",
        "| ReleaseBaselinePort | 发布用例 | package/release | 从有效工程基线形成 Release Baseline 或明确失败 |\n| RuntimeSnapshotBuildPort | 发布用例 | package/release | 从 Release Baseline 派生 RuntimeSnapshot 或明确失败 |\n| RuntimePackageBuildPort | 发布用例 | package/release | 从 RuntimeSnapshot 构建 RuntimePackage、清单、摘要和证据 |\n| RuntimePackagePort | Runtime、deployment | package/release | 不可变、已验证、版本绑定且可接纳的 RuntimePackage |",
        rel,
    )
    text = replace_once(
        text,
        "| current | 模型体系总体设计已生效；资产/包领域类型、Repository 和服务实现、Designer 目录投影、部分内置工业资源与测试存在；ProjectDocument 和资产契约仍未完全冻结。 |",
        "| current | 《Huayan 模型体系设计》0.13 已生效；资产/包领域类型、Repository 和服务实现、Designer 目录投影、部分内置工业资源与测试存在；ProjectDocument、AssetPackage 与 RuntimePackage 机器契约仍需按代码和 Schema 证据判断。 |",
        rel,
    )
    text = replace_once(
        text,
        "| target | 内置与用户资产共享受控登记、依赖解析、实例化、工程追踪、离线包和发布锁定闭环，并持续符合模型体系总体设计。 |",
        "| target | 内置与用户资产共享受控登记、依赖解析、实例化、工程追踪、AssetPackage 离线分发、Release Baseline、RuntimeSnapshot 与 RuntimePackage 闭环，并持续符合《Huayan 模型体系设计》0.13。 |",
        rel,
    )
    text = replace_once(
        text,
        "验证至少覆盖：标识/版本冲突、依赖闭包与循环、摘要篡改、路径逃逸、资源缺失、兼容拒绝、能力符合性、事务回滚、显式升级差异、示例工程正常打开、离线无网络运行、发布重建一致性以及 Runtime 拒绝未批准产物。",
        "验证至少覆盖：标识/版本冲突、依赖闭包与循环、摘要篡改、路径逃逸、资源缺失、兼容拒绝、能力符合性、事务回滚、显式升级差异、Sample Project 正常打开、离线无网络构建、Release Baseline/RuntimeSnapshot/RuntimePackage 重建一致性以及 Runtime 拒绝未接纳 RuntimePackage。",
        rel,
    )
    text = replace_once(
        text,
        "资产、模板、套件和发布产物是复用或交付载体，不是与《Huayan 模型体系设计》并列的模型语义来源。",
        "AssetPackage、Template、Kit、RuntimeSnapshot 和 RuntimePackage 是复用、投影或交付载体，不是与《Huayan 模型体系设计》并列的模型语义来源。",
        rel,
    )
    save(rel, text)


def align_project_document() -> None:
    rel = "05-软件设计/工程文档模型详细设计.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "覆盖工程文档内存表示与持久化映射、编辑命令、修订、校验、保存/打开、故障恢复、旧格式转换和下游只读装载。字段、类型、必填性和约束只以 `schemas/project-document.schema.json` 为机器事实源；本文不复制完整或局部实例。",
        "覆盖工程文档内存表示与持久化映射、编辑命令、修订、校验、保存/打开、故障恢复、旧格式转换和向发布链交接固定工程修订。字段、类型、必填性和约束只以 `schemas/project-document.schema.json` 为机器事实源；本文不复制完整或局部实例。",
        rel,
    )
    text = replace_once(
        text,
        "ProjectDocument 是工程持久化聚合，不是 UI 状态容器、运行实时状态或发布制品。Designer 持续编辑工程工作副本；engineering.project 管理修订和持久化生命周期；发布链使用经校验的固定修订；Runtime 只读装载已批准派生产物或工程语义。",
        "ProjectDocument 是工程持久化聚合，不是 UI 状态容器、运行实时状态、Release Baseline、RuntimeSnapshot 或 RuntimePackage。Designer 持续编辑工程工作副本；engineering.project 管理修订和持久化生命周期；发布链只把经校验的固定工程修订作为来源；生产 Runtime 只读装载已接纳 RuntimePackage。",
        rel,
    )
    chain = """## 工程到生产运行的交接链

```text
ProjectDocument 工作副本
→ Project Revision
→ Effective Engineering Baseline
→ Release Candidate
→ Release Baseline
→ RuntimeSnapshot
→ RuntimePackage
→ Deployment / Load / Admission / Activation
```

工程文档模型的责任止于固定、已验证工程修订及其发布来源交接。Release Baseline、RuntimeSnapshot 和 RuntimePackage 分别由发布/包责任域拥有；Runtime 不通过 ProjectDocument 端口补齐或修改生产运行语义。

"""
    text = replace_once(text, "## 逻辑组成与边界\n", chain + "## 逻辑组成与边界\n", rel)
    text = replace_once(
        text,
        "| 运行装载端口 | 提供固定、已验证、只读语义 | 修改工程工作副本 |",
        "| 发布源交接端口 | 向发布用例提供固定、已验证工程修订及依赖追踪 | 构建 RuntimePackage、向 Runtime 暴露可变工程或修改工作副本 |",
        rel,
    )
    text = replace_once(
        text,
        "- 发布和 Runtime 装载必须重新核验版本与兼容，不信任 Designer 本地成功状态。",
        "- 发布链必须重新核验固定工程修订的版本与兼容；RuntimePackage 构建和 Runtime Admission 分别核验自身输入，不信任 Designer 本地成功状态，也不重新装载 ProjectDocument。",
        rel,
    )
    text = replace_once(
        text,
        "| PublishedProjectPort | 发布链、Runtime | 工程/包能力 | 固定、已验证、版本绑定的只读输入 |",
        "| ReleaseProjectSourcePort | 发布链 | 工程应用核心 | 固定、已验证、版本绑定的 Project Revision / Effective Engineering Baseline；不得供生产 Runtime 直接装载 |",
        rel,
    )
    text = replace_once(
        text,
        "| target | 编辑命令、引用索引、分层校验、原子持久化、恢复、转换和只读发布装载围绕统一端口闭环。 |",
        "| target | 编辑命令、引用索引、分层校验、原子持久化、恢复、转换和固定工程修订发布源交接围绕统一端口闭环；RuntimePackage 构建与装载由发布/运行责任域完成。 |",
        rel,
    )
    text = replace_once(
        text,
        "- 发布与 Runtime 重新装载、依赖失效和版本拒绝测试。",
        "- 发布链重新读取固定工程修订、依赖失效和版本拒绝测试；RuntimePackage Admission/装载测试由 Runtime 与发布测试负责。",
        rel,
    )
    save(rel, text)


def align_designer() -> None:
    rel = "05-软件设计/Designer核心详细设计.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "预览/仿真从固定、已验证的工程快照启动，使用独立预览会话；不直接运行 Designer 的可变对象。预览中的实时值、临时操作和模拟状态属于运行投影，不写回工程。",
        "预览/仿真从固定、已验证的工程修订投影（Preview Engineering Snapshot）启动，使用独立预览会话；该投影不是生产 RuntimeSnapshot，也不直接运行 Designer 的可变对象。预览中的实时值、临时操作和模拟状态属于非生产运行投影，不写回工程。",
        rel,
    )
    save(rel, text)


def align_runtime() -> None:
    rel = "05-软件设计/Runtime核心详细设计.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "定义 Runtime 对已批准发布产物的验证装载、运行实例、数据质量、绑定、规则/事件、动作、告警、趋势、页面投影、生命周期、诊断和恢复设计，使运行事实与工程事实分离，并落实外部控制和功能安全边界。",
        "定义 Runtime 对已接纳 RuntimePackage 的验证装载、RuntimeSnapshot 执行、运行实例、数据质量、绑定、规则/事件、动作、告警、趋势、页面投影、生命周期、诊断和恢复设计，使运行事实与工程事实分离，并落实外部控制和功能安全边界。",
        rel,
    )
    text = replace_once(
        text,
        "2. 工程定义、发布制品、运行实例、实时状态、历史和审计是不同事实域。",
        "2. 工程定义/实例、Release Baseline、RuntimeSnapshot、RuntimePackage、运行实例、实时状态、历史和审计是不同事实域。",
        rel,
    )
    text = replace_once(
        text,
        "| Package/Deployment Adapter | 制品读取、完整性、版本、配置和回滚入口 | 静默修改工程或运行语义 |",
        "| Package/Deployment Adapter | RuntimePackage 读取、完整性、版本、部署配置和回滚入口 | 静默修改 Release Baseline、RuntimeSnapshot、工程或运行语义 |",
        rel,
    )
    text = replace_once(text, "7. 记录制品、工程、配置、验证、启动结果和诊断关联。", "7. 记录 RuntimePackage、RuntimeSnapshot、Release Baseline/工程修订追踪、配置、验证、启动结果和诊断关联。", rel)
    text = replace_once(
        text,
        "运行实例至少具有唯一实例 ID、制品身份、工程修订、配置版本、启动代次、生命周期状态和诊断上下文；具体字段由代码契约决定。",
        "运行实例至少具有唯一实例 ID、RuntimePackage 身份、RuntimeSnapshot/Release Baseline 与工程修订追踪、配置版本、启动代次、生命周期状态和诊断上下文；具体字段由代码契约决定。",
        rel,
    )
    text = replace_once(
        text,
        "运行配置与工程、制品、秘密分离并版本绑定。秘密只通过受控引用和外部设施解析，不进入 ProjectDocument、发布通用清单、日志或 UI。配置缺失、撤销或不兼容默认失败关闭或进入已批准的受限模式。",
        "运行配置与工程修订、Release Baseline、RuntimeSnapshot、RuntimePackage 和秘密分离并版本绑定。秘密只通过受控引用和外部设施解析，不进入 ProjectDocument、RuntimePackage 通用清单、日志或 UI。配置缺失、撤销或不兼容默认失败关闭或进入已批准的受限模式。",
        rel,
    )
    text = replace_once(
        text,
        "当前基线不批准绕过发布链的通用热修改。在线诊断只读；受控发布通过新的固定制品与部署过程生效。运行变化回流 Designer 时形成差异/ChangeSet，经人工合并、验证和新修订后重新发布。",
        "当前基线不批准绕过发布链的通用热修改。在线诊断只读；受控发布通过新的 RuntimePackage 与 Deployment/Load/Admission/Activation 过程生效。运行变化回流 Designer 时形成差异/ChangeSet，经人工合并、验证和新修订后重新发布。",
        rel,
    )
    text = replace_once(
        text,
        "| PublishedArtifactPort | Lifecycle | package/release Adapter | 不可变、已验证、兼容的运行输入 |",
        "| RuntimePackagePort | Lifecycle | package/release Adapter | 不可变、已验证、版本绑定且通过接纳条件的 RuntimePackage |",
        rel,
    )
    text = replace_once(
        text,
        "| target | Runtime App、engine、binding、monitor、Adapter 和 history 围绕不可变发布输入、质量与明确动作结果闭环。 |",
        "| target | Runtime App、engine、binding、monitor、Adapter 和 history 围绕已接纳 RuntimePackage、RuntimeSnapshot、质量与明确动作结果闭环。 |",
        rel,
    )
    text = replace_once(
        text,
        "- 制品来源、摘要、版本、依赖、资源与兼容正反例；半装载实例不可见。",
        "- RuntimePackage 来源、摘要、版本、RuntimeSnapshot/Release Baseline 追踪、依赖、资源与兼容正反例；半装载实例不可见。",
        rel,
    )
    save(rel, text)


def align_designer_ia() -> None:
    rel = "06-体验设计/Designer信息架构与页面基线.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "| P20 | 预览与仿真 | 从固定、已验证的工程快照启动隔离预览或仿真 |",
        "| P20 | 预览与仿真 | 从固定、已验证的工程修订投影启动隔离预览或仿真；该投影不是生产 RuntimeSnapshot |",
        rel,
    )
    text = replace_once(
        text,
        "| P23 | 构建、发布与证据 | 发起版本绑定的构建/发布任务并呈现校验、制品、失败和审计证据 |",
        "| P23 | 构建、发布与证据 | 发起 Release Baseline、RuntimeSnapshot、RuntimePackage 构建任务并呈现校验、失败、部署准备和审计证据 |",
        rel,
    )
    save(rel, text)


def align_release_standard() -> None:
    rel = "11-版本发布/发布构建与制品验证规范.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "定义 Huayan 发布构建、安装树、Qt 部署、CPack 制品、解包复验、供应链材料和发布门禁，保证交付物来自可重现的机器链路，而不是人工复制与压缩。",
        "定义 Huayan 软件产品发布构建、安装树、Qt 部署、CPack 安装/分发包、解包复验、供应链材料和发布门禁，保证软件产品交付物来自可重现的机器链路，而不是人工复制与压缩。",
        rel,
    )
    boundary = """## 与工业应用 RuntimePackage 的边界

本文中的“软件产品包”“CPack 包”“安装包”和“制品”指 Huayan 软件产品自身的安装/分发结果，可以包含 Designer、Runtime 可执行程序、后台服务、内置资产、Sample Project 和文档。

工业应用 RuntimePackage 是从某一 Release Baseline 派生 RuntimeSnapshot 后，面向目标环境构建的运行交付容器。两者必须分离：

- CPack 软件产品包不是 RuntimePackage；
- 软件产品版本、RuntimePackage 版本、工程修订、Release Baseline 和部署版本分别管理；
- 软件产品包可以携带用于 smoke 的受控样例 RuntimePackage，但不得用 Sample Project 或 ProjectDocument 直接替代 RuntimePackage；
- CPack 的解包成功、软件启动成功不证明某个工业应用 RuntimePackage 已通过 Admission 或 Activation。

"""
    text = replace_once(text, "## 发布原则\n", boundary + "## 发布原则\n", rel)
    text = replace_once(text, "4. 后台和网关执行最小生命周期检查。", "4. 后台和网关执行最小生命周期检查；Runtime 使用经正常应用发布链构建的受控样例 RuntimePackage 完成装载 smoke。", rel)
    text = replace_once(text, "Runtime 启动并加载稳定样例工程。", "Runtime 启动并装载由稳定 Sample Project 经 Release Baseline → RuntimeSnapshot → RuntimePackage 链生成的受控样例 RuntimePackage。", rel)
    text = replace_once(
        text,
        "- 本规范不授权修改产品版本号或发布渠道。",
        "- 本规范不授权修改产品版本号或发布渠道，也不定义工业应用 RuntimePackage 的机器格式、Admission 或 Activation 规则。",
        rel,
    )
    text = replace_once(
        text,
        "- [构建系统设计](../05-软件设计/构建系统设计.md)",
        "- [Huayan 模型体系设计](../04-系统架构/Huayan模型体系设计.md)\n- [模型与资产详细设计](../05-软件设计/模型与资产详细设计.md)\n- [构建系统设计](../05-软件设计/构建系统设计.md)",
        rel,
    )
    save(rel, text)


def validate_content() -> None:
    required = {
        "05-软件设计/模型与资产详细设计.md": ["AssetPackage", "Release Baseline", "RuntimeSnapshot", "RuntimePackage", "不创建第二套在线工程"],
        "05-软件设计/工程文档模型详细设计.md": ["工程到生产运行的交接链", "ReleaseProjectSourcePort", "不得供生产 Runtime 直接装载"],
        "05-软件设计/Designer核心详细设计.md": ["Preview Engineering Snapshot", "不是生产 RuntimeSnapshot"],
        "05-软件设计/Runtime核心详细设计.md": ["RuntimePackagePort", "已接纳 RuntimePackage", "不得直接装载可变 ProjectDocument"],
        "06-体验设计/Designer信息架构与页面基线.md": ["该投影不是生产 RuntimeSnapshot", "Release Baseline、RuntimeSnapshot、RuntimePackage"],
        "11-版本发布/发布构建与制品验证规范.md": ["与工业应用 RuntimePackage 的边界", "CPack 软件产品包不是 RuntimePackage", "受控样例 RuntimePackage"],
    }
    for rel, terms in required.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        missing = [term for term in terms if term not in text]
        if missing:
            raise RuntimeError(f"{rel}: required alignment missing: {missing}")

    forbidden = {
        "05-软件设计/模型与资产详细设计.md": ["| 工程快照 |", "Runtime 只读装载批准产物", "PublishedArtifactPort"],
        "05-软件设计/工程文档模型详细设计.md": ["Runtime 只读装载已批准派生产物或工程语义", "PublishedProjectPort"],
        "05-软件设计/Designer核心详细设计.md": ["固定、已验证的工程快照启动"],
        "05-软件设计/Runtime核心详细设计.md": ["PublishedArtifactPort", "新的固定制品与部署过程"],
        "06-体验设计/Designer信息架构与页面基线.md": ["固定、已验证的工程快照启动"],
    }
    for rel, terms in forbidden.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        present = [term for term in terms if term in text]
        if present:
            raise RuntimeError(f"{rel}: obsolete wording remains: {present}")


def main() -> None:
    align_assets()
    align_project_document()
    align_designer()
    align_runtime()
    align_designer_ia()
    align_release_standard()
    validate_content()
    print(f"aligned {len(DOC_META)} documents")


if __name__ == "__main__":
    main()
