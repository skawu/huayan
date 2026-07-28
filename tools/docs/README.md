# Huayan 文档治理工具

本目录提供 V7.1 文档体系的离线可执行门禁。

```bash
python tools/docs/inventory.py
python tools/docs/render_control_header.py --check
python tools/docs/validate_docs.py
python tools/docs/validate_docs.py --changed-base origin/main
```

- `inventory.py` 扫描中央文档、代码旁文档和文档资产，生成迁移台账 CSV。
- `validate_docs.py` 检查四语言目录白名单、本地化状态、统一文档外壳、元数据及旧目录新增。
- `rules.json` 是目录、状态和基础元数据规则的机器可读来源。

脚本只使用 Python 标准库，不得默认联网安装依赖。
