#!/usr/bin/env python3
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ZH = ROOT / "docs/zh-CN"
DATE = "2026-08-03"

DOCS = {
    "00-文档治理/项目术语表.md": ("1.3", "文档治理负责人", "补齐工程、资产与发布运行事实链术语"),
    "04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md": ("1.1", "架构负责人", "纠正 ProjectDocument 与生产 RuntimePackage 的交接边界"),
    "04-系统架构/模型驱动核心架构.md": ("1.5", "架构负责人", "统一模型驱动核心的发布构建与运行接纳端口"),
    "06-体验设计/体验设计原则.md": ("1.1", "体验设计负责人", "统一跨 Designer 与 Runtime 的工程语义和制品边界"),
}


def replace_meta(text: str, key: str, value: str) -> str:
    updated, count = re.subn(rf"(?m)^{re.escape(key)}:.*$", f"{key}: {value}", text, count=1)
    if count != 1:
        raise RuntimeError(f"metadata key {key!r} missing or duplicated")
    return updated


def add_trace(text: str) -> str:
    inline = re.search(r"(?m)^trace_links:\s*\[(.*?)\]\s*$", text)
    if inline:
        values = inline.group(1).strip()
        for value in ('"#1209"', '"#1216"'):
            if value not in values:
                values = f"{values}, {value}" if values else value
        return text[: inline.start()] + f"trace_links: [{values}]" + text[inline.end() :]
    block = re.search(r"(?m)^trace_links:\s*$", text)
    if not block:
        raise RuntimeError("trace_links missing")
    insertion = ""
    for value in ("#1209", "#1216"):
        if f'"{value}"' not in text:
            insertion += f'\n  - "{value}"'
    return text[: block.end()] + insertion + text[block.end() :]


def append_revision(text: str, revision: str, owner: str, summary: str) -> str:
    marker = text.find("## 修订记录")
    if marker < 0:
        raise RuntimeError("revision section missing")
    separator = text.find("|---|---|---|---|---|", marker)
    if separator < 0:
        raise RuntimeError("revision table separator missing")
    end = text.find("\n", separator)
    return text[: end + 1] + f"| {revision} | {DATE} | {summary} | {owner} | 项目负责人 |\n" + text[end + 1 :]


def prepare(rel: str) -> str:
    revision, owner, summary = DOCS[rel]
    text = (ZH / rel).read_text(encoding="utf-8")
    text = replace_meta(text, "document_revision", f'"{revision}"')
    text = replace_meta(text, "approved_on", DATE)
    text = replace_meta(text, "effective_on", DATE)
    text = replace_meta(text, "last_reviewed", DATE)
    text = add_trace(text)
    return append_revision(text, revision, owner, summary)


def replace_once(text: str, old: str, new: str, rel: str) -> str:
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"{rel}: expected one occurrence of {old!r}, got {count}")
    return text.replace(old, new, 1)


def save(rel: str, text: str) -> None:
    (ZH / rel).write_text(text.rstrip() + "\n", encoding="utf-8")


def align_glossary() -> None:
    rel = "00-文档治理/项目术语表.md"
    text = prepare(rel)
    old = "| ProjectDocument | Designer 与 Runtime 之间的持久化工程文档契约；正式规范只描述格式和约束，不包含具体实例 | [ADR-HY-008](../04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md) |"
    new = """| ProjectDocument | Designer 与工程服务使用的工程持久化聚合；它是发布来源，不是生产 Runtime 的直接装载输入，正式规范只描述格式和约束，不包含具体实例 | [ADR-HY-008](../04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md) |
| AssetPackage | 资产、资源、依赖和兼容声明的版本化分发容器；导入后先验证和登记，再由工程显式实例化，不是 RuntimePackage | [模型与资产详细设计](../05-软件设计/模型与资产详细设计.md) |
| Release Baseline | 从固定、已验证工程修订和锁定依赖形成的发布批准基线，是 RuntimeSnapshot 的派生来源 | [Huayan 模型体系设计](../04-系统架构/Huayan模型体系设计.md) |
| RuntimeSnapshot | 从 Release Baseline 派生的不可变运行语义快照，不等于 ProjectDocument、预览快照或运行状态 | [Huayan 模型体系设计](../04-系统架构/Huayan模型体系设计.md) |
| RuntimePackage | 封装 RuntimeSnapshot、锁定依赖、资源和完整性证据的工业应用运行交付容器；生产 Runtime 只装载已接纳 RuntimePackage | [Runtime 架构](../04-系统架构/Runtime架构.md) |
| CPack 软件产品包 | 由 CPack 构建的 Huayan 软件安装/分发包，可包含可执行程序和内置资产；不等于工业应用 RuntimePackage | [发布构建与制品验证规范](../11-版本发布/发布构建与制品验证规范.md) |"""
    text = replace_once(text, old, new, rel)
    text = replace_once(
        text,
        "| 业务逻辑运行实例 | Runtime 根据已发布业务逻辑创建的一次受控执行过程；属于运行事实，不回写工程定义 | [ADR-HY-011](../04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md) |",
        "| 业务逻辑运行实例 | Runtime 从已接纳 RuntimePackage 的 RuntimeSnapshot 中取得业务逻辑运行投影后创建的一次受控执行过程；属于运行事实，不回写工程定义 | [ADR-HY-011](../04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md) |",
        rel,
    )
    text = replace_once(
        text,
        "- 本次评审基线中的业务逻辑引擎术语只有在 ADR-HY-011 及相关文档生效后，才成为 main 分支当前有效事实。",
        "- 业务逻辑引擎术语服从当前已生效的 ADR-HY-011 及其上位模型规范；后续变更必须先修改权威来源，再同步本表。",
        rel,
    )
    save(rel, text)


def align_project_document_adr() -> None:
    rel = "04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "适用于 Designer 保存、工程服务管理、Runtime 构建与加载、Schema 生成参考、旧工程迁移、序列化测试和正式文档。",
        "适用于 Designer 保存、工程服务管理、发布链读取固定工程修订、Schema 生成参考、旧工程迁移、序列化测试和正式文档；生产 Runtime 只消费已接纳 RuntimePackage，不直接加载 ProjectDocument。",
        rel,
    )
    text = replace_once(
        text,
        "schemas/project-document.schema.json 是工程持久化 ProjectDocument 的唯一目标机器事实源。它当前是与 ProjectRepository 和序列化测试闭环的已验证基线，但在版本、字段约束和 Runtime 加载闭环全部完成前不得称为完全冻结。",
        "schemas/project-document.schema.json 是工程持久化 ProjectDocument 的唯一目标机器事实源。它当前是与 ProjectRepository 和序列化测试闭环的已验证基线，但在版本、字段约束、Release Baseline 派生以及 RuntimePackage 构建与接纳闭环全部完成前不得称为完全冻结。",
        rel,
    )
    text = replace_once(
        text,
        "Designer、工程服务与 Runtime 最终必须围绕同一 ProjectDocument。Designer 的窗口布局、工作区状态和撤销栈使用独立 sidecar，不进入 ProjectDocument。",
        "Designer 与工程服务围绕同一 ProjectDocument 和工程修订协作；发布链只读取固定、已验证的工程修订形成 Release Baseline，再派生 RuntimeSnapshot 并构建 RuntimePackage。生产 Runtime 不直接读取 ProjectDocument，只装载已接纳 RuntimePackage。Designer 的窗口布局、工作区状态和撤销栈使用独立 sidecar，不进入 ProjectDocument。",
        rel,
    )
    text = replace_once(
        text,
        "6. 通过序列化 round-trip、旧格式迁移与 Runtime 加载测试。",
        "6. 通过序列化 round-trip、旧格式迁移、Release Baseline/RuntimeSnapshot 派生、RuntimePackage 构建与 Runtime 接纳/装载测试。",
        rel,
    )
    save(rel, text)


def align_core_architecture() -> None:
    rel = "04-系统架构/模型驱动核心架构.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "- 输出：通过唯一机器契约校验的工程修订、业务逻辑定义、资产引用、问题清单、发布输入和可追踪诊断。",
        "- 输出：通过唯一机器契约校验的工程修订、工业应用业务逻辑聚合、资产引用、问题清单，以及 Release Baseline、RuntimeSnapshot、RuntimePackage 构建输入/结果和可追踪诊断。",
        rel,
    )
    text = replace_once(
        text,
        "- 编辑端口面向 Designer 与工程服务；装载端口面向发布链和 Runtime；扩展端口面向经验证的模型、组件、业务逻辑模板、业务节点和 Adapter 描述。",
        "- 编辑端口面向 Designer 与工程服务；发布构建端口从固定工程修订形成 Release Baseline、RuntimeSnapshot 与 RuntimePackage，Runtime 接纳端口只消费 RuntimePackage；扩展端口面向经验证的模型、组件、业务逻辑模板、业务节点和 Adapter 描述。",
        rel,
    )
    text = replace_once(
        text,
        "| current | ProjectDocument 唯一持久化机器源、部分工程持久化与校验代码、目标目录和服务骨架已存在；模型体系总体设计已建立，业务逻辑引擎尚无完整实现闭环。 |",
        "| current | ProjectDocument 唯一持久化机器源、部分工程持久化与校验代码、目标目录和服务骨架已存在；《Huayan 模型体系设计》0.13 已生效，业务逻辑引擎及 RuntimePackage 目标链尚无完整实现闭环。 |",
        rel,
    )
    save(rel, text)


def align_experience_principles() -> None:
    rel = "06-体验设计/体验设计原则.md"
    text = prepare(rel)
    text = replace_once(
        text,
        "Huayan 是模型驱动工业应用平台。Designer 是工业应用工程 IDE，Runtime 是发布工程的运行承载；二者不以传统 SCADA/HMI 页面堆叠为产品上位定义。",
        "Huayan 是模型驱动工业应用平台。Designer 是工业应用工程 IDE，Runtime 是已接纳 RuntimePackage 的运行承载；二者不以传统 SCADA/HMI 页面堆叠为产品上位定义。",
        rel,
    )
    text = replace_once(
        text,
        "2. 同一工程格式贯穿构建、校验、发布和运行；界面不复制第二份字段事实。",
        "2. 同一工程语义贯穿构建、校验、发布和运行，但工程持久化、RuntimeSnapshot、RuntimePackage 与运行状态是不同受控表示；界面不复制第二份字段事实。",
        rel,
    )
    text = replace_once(
        text,
        "4. Runtime 只读装载发布工程；运行状态不隐式回写 ProjectDocument。",
        "4. Runtime 只读装载已接纳 RuntimePackage 并执行其中的 RuntimeSnapshot，不直接装载可变 ProjectDocument；运行状态不隐式回写工程事实。",
        rel,
    )
    save(rel, text)


def validate() -> None:
    required = {
        "00-文档治理/项目术语表.md": ["AssetPackage", "Release Baseline", "RuntimeSnapshot", "RuntimePackage", "CPack 软件产品包", "不是生产 Runtime 的直接装载输入"],
        "04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md": ["生产 Runtime 不直接读取 ProjectDocument", "RuntimePackage 构建与接纳闭环"],
        "04-系统架构/模型驱动核心架构.md": ["Runtime 接纳端口只消费 RuntimePackage", "《Huayan 模型体系设计》0.13 已生效"],
        "06-体验设计/体验设计原则.md": ["同一工程语义贯穿", "Runtime 只读装载已接纳 RuntimePackage"],
    }
    forbidden = {
        "00-文档治理/项目术语表.md": ["Designer 与 Runtime 之间的持久化工程文档契约"],
        "04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md": ["Runtime 构建与加载", "最终必须围绕同一 ProjectDocument"],
        "06-体验设计/体验设计原则.md": ["同一工程格式贯穿构建", "Runtime 只读装载发布工程"],
    }
    for rel, terms in required.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        missing = [term for term in terms if term not in text]
        if missing:
            raise RuntimeError(f"{rel}: required terms missing: {missing}")
    for rel, terms in forbidden.items():
        text = (ZH / rel).read_text(encoding="utf-8")
        present = [term for term in terms if term in text]
        if present:
            raise RuntimeError(f"{rel}: obsolete terms remain: {present}")


def main() -> None:
    align_glossary()
    align_project_document_adr()
    align_core_architecture()
    align_experience_principles()
    validate()
    print(f"aligned {len(DOCS)} contract, glossary and experience documents")


if __name__ == "__main__":
    main()
