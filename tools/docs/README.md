# Huayan 文档治理工具

本目录提供 V7.1 文档体系的离线可执行门禁。

```bash
python -m unittest discover -s tools/docs -p "test_*.py"
python tools/docs/inventory.py
python tools/docs/render_control_header.py --check
python tools/docs/check_product_identity.py
python tools/docs/validate_docs.py
python tools/docs/validate_docs.py --changed-base origin/main
python tools/docs/validate_docs.py --strict-legacy
```

- `inventory.py` 无后缀遗漏地扫描 `docs/` 全部中央文档资产，并补充仓库和组件级文档入口，生成文档资产台账 CSV。
- `validate_docs.py` 检查四语言目录白名单、本地化状态、统一文档外壳、治理所有者控制、元数据、严格遗留路径及已下线路径回流，并调用产品身份防漂移检查。
- `check_product_identity.py` 只拦截现行入口中明确错误的上位产品冠名和定义；真实 SCADA/HMI 行业场景及 `HuayanSCADA`/`SCADARuntime` 兼容 token 不在自动替换范围。对应 `test_product_identity.py` 覆盖错误定位与合法场景反例。
- 稳定模式同时使用 `--changed-base` 与 `--strict-legacy`：基线无法解析时失败关闭，遗留路径、禁止片段和已下线路径必须持续清零。
- `rules.json` 是目录、状态和基础元数据规则的机器可读来源。

脚本只使用 Python 标准库，不得默认联网安装依赖。

## 接续检查（#2368 / #3081）
接续前由连接工具实际回读 main/develop AGENTS、产品定义、#2368 R9五项A、#3080 R8/COM-01、#3094最新阶段、#2908队列、当前任务/PR与前序结果；失败或冲突先恢复事实。此要求不恢复已废止的ADS/HyAgent控制体系。
可选辅助检查（不是日常研发准入；真实来源回读仍必须完成）：`python tools/docs/check_product_identity.py --handoff handoff.json --fresh-sources fresh.json`。
两个输入均包含 identity、decisions、stage、goal、execution、rules；每项为 `{"value":"实际基线内容","sources":[{"url":"https://github.com/skawu/huayan/issues/2368#issuecomment-6817437882","revision":"6817437882","read_at":"本轮ISO时间含时区","text_sha256":"实际源字节SHA256"}]}`。
identity 的 value 为正式定位原句、换行、Designer/Runtime工作方式原句（见AGENTS）。其它value为本轮回读的明确结论，来源必须支持结论。
fresh.json 由本轮独立回读构成，不能复制handoff自证；比较内容、来源/版本/摘要，要求读取时间在一小时内且不在未来。源变化必须重新回读，不能以一小时内为理由沿用已知旧版本。辅助检查对超时、缺项、缺来源、冲突返回失败；仅暂停依赖未核实事实的任务，其他独立工作继续。JSON回执不是第二事实源，也不能证明Agent实际联网或替代语义审查；外部执行器须显式调用才能阻断执行。本工具不声称已控制ChatGPT平台调度。
历史归档和 docs/evidence 快照不作当前文案扫描；其被重新提升为活跃入口前必须按当前身份检查。保留历史证据与合法行业应用/兼容标识，不做全仓禁词。

